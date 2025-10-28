/*
    Shell Program: Marco Given
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include "helpers.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

// #include <sys/wait.h>
// #include <sys/types.h>

// Function Prototypes
int is_builtin(const char *cmd);
int run_builtin(char **argv);
int run_external(char **argv);
int helpFunc(char **argv);
int pwdFunc();
int cdFunc(char **argv);
char *path_search(const char *cmd);
static int checkRedirection(char **argv, char **fileIn, char **fileOut);
void run_pipe(char *line);

pid_t bg_pids[100]; // bg process PIDs store globally
int numBG = 0; // count of bg processes
int numJob = 1;

int main (int argc, char *argv[]) {

    while(true){
       fputs("shell> ", stdout);

        char buffer[1000];
        if (!fgets(buffer, sizeof(buffer), stdin)){
            break;
        }

        // print prompt each time enter empty
        buffer[strcspn(buffer, "\n")] = '\0';
        if (buffer[0] == '\0'){
            continue; 
        }

        // Pipe check first before normal program exec
        if(strchr(buffer, '|')) {
            // copy line because pipe function tokenizes separately in pipe func
            char *line_copy = strdup(buffer);
            if (!line_copy) { 
                perror("strdup"); 
                continue; 
            }
            run_pipe(line_copy);
            free(line_copy);
            continue;
        }

        char *line = strdup(buffer);
        // if not builtin, add exec here
        // * supplied parser code
        char **array = parse(line," \t");

        if(is_builtin(array[0])){
            run_builtin(array);
        } else {
            run_external(array);
        }
        free(array);
        free(line);
    }
    return 0;
}


// check if its a builtin or not - (core shell for builtins)
int is_builtin(const char *cmd) {
    if(strcmp(cmd, "help") == 0){ return 1; }
    if(strcmp(cmd, "exit") == 0){ return 1; }
    if(strcmp(cmd, "pwd") == 0){ return 1; }
    if(strcmp(cmd, "cd") == 0){ return 1; }
    if(strcmp(cmd, "wait") == 0){ return 1;}
    return false;
}



// call function based on input - (core shell for builtins)
int run_builtin(char **argv) {
    
    const char *cmd = argv[0];
    if(strcmp(cmd, "help") == 0){
        helpFunc(argv);

    // exit builtin command    
    } else if (strcmp(cmd, "exit") == 0){
        exit(0);
    } else if(strcmp(cmd, "pwd") == 0) {
        pwdFunc();
    } else if (strcmp(cmd, "cd") == 0) {
        cdFunc(argv);

    // wait builtin command
    } else if (strcmp(cmd, "wait") == 0){
        if (numBG == 0){
            fputs("Error: No background job\n", stdout);
            return 0;
        }

        for(int i = 0; i < numBG; i++){
            int status;

            // wait for each index PID/process to finish
            pid_t pid = waitpid(bg_pids[i], &status, 0);

            if(pid > 0){
                printf("PID %d finished.\n", pid);
            } else if (pid == -1){
                perror("waitpid");
            }
        }
        numBG = 0; // clear process count
        return 0;
    }
    return 0;
}



// Run external program 
int run_external(char **argv){
    
    if(!argv) {    return 1; }
    // Set up for redirection
    char *fileIn = NULL;
    char *fileOut = NULL;
    if(checkRedirection(argv, &fileIn, &fileOut) < 0) { // error in arguments 
        return -1;
    }

    char *program;
    if(strchr(argv[0], '/')){
        // Use path as is - Program execution from shell with full program path
        program = strdup(argv[0]);
    } else {
        // Program execution from shell without explicit path execution
        // Without explicit path -> search directories in PATH environment variable
        program = path_search(argv[0]);
    }

    if(!program){
        fputs("Error: Program not found\n", stdout);
        return 1;
    }

    // check if last argument includes & --> BACKGROUND PROCESSES
    // * Implementation of running a program in the background 
    int bg = 0;
    int last = 0;

    // go to last argument of command
    while(argv[last] != NULL){ 
        last++;
    }

    // if last argument is & mark as background processes
    if(last > 0 && strcmp(argv[last - 1], "&") == 0){
        bg = 1;
        argv[last - 1] = NULL;
    }
    // end bg process check

    // * Use of fork
    pid_t p = fork();
    if (p < 0){
        perror("Fork failed");
        free(program);
        return 1;

    // return 0 = child process
    } else if (p == 0){
        // stdin redirection {process name} < {file}
        if (fileIn) {
            int fileDescIn = open(fileIn, O_RDONLY);
            if (fileDescIn < 0) {
                perror(fileIn);
                _exit(1);
            }

            // standard input file descriptor -> 0
            if(dup2(fileDescIn, 0) < 0){
                perror(fileIn);
                close(fileDescIn);
                _exit(1);
            }
            close(fileDescIn);
        }

        // stdout redirection {process name} > {file}
        if (fileOut){
            // open file in write only or if it doesn't exist create file, or if file exists wipe it (truncate), 0644 sets file perms
            int fileDescOut = open(fileOut, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fileDescOut < 0) {
                perror(fileOut);
                _exit(1);
            }

            // standard output file descriptor -> 1
            if(dup2(fileDescOut, 1) < 0){
                perror(fileOut);
                close(fileDescOut);
                _exit(1);
            }
            close(fileDescOut);
        }

        // REGULAR EXEC FROM PREVIOUS
        // * use of execv()
        execv(program, argv);

        // OR if execv fail
        perror(program);
        _exit(1); // terminate immediately (Different from exit() ? )
        
    // ELSE --> return non-zero = in the parent process (shell)
    } else {

        // * Implementation of running a program in the background 
        if(bg){
            bg_pids[numBG++] = p;
            // mimic actual shell behavior of displaying PID
            printf("[%d] %d\n", numJob++, p);
        } else {
            // moved existing logic parent process sect
            int status = 0;
            if(waitpid(p, &status, 0) < 0){ // wait until child finishes & print error - avoid ZOMBIE process (new prompt b4 child finish)
                perror("waitpid");
            }
        }
    }
    free(program);
    return 0;
}



// Function for "Program execution from shell w/o explicit path execution"
char *path_search(const char *cmd){
    if(!cmd) { return NULL; }

    const char *path = getenv("PATH"); 
    if(!path){ return NULL; }

    char *cpPath = strdup(path); 
    if(!cpPath) { return NULL; }

    char *dir = strtok(cpPath, ":"); // directory string before :
    while (dir) {
        const char *prefix;
        if (*dir == '\0') { // if current directory or not
            prefix = ".";
        } else {
            prefix = dir;
        }

        size_t size = strlen(prefix) + 1 + strlen(cmd) + 1; // size to build path = dir + / + command + \0
        char *full_path = (char *)malloc(size); // allocate size for new full path string 
        if (!full_path) {
            free(cpPath);
            return NULL;
        }

        // build path with prefix + command
        snprintf(full_path, size, "%s/%s", prefix, cmd);
        
        // access() - check if file exists & permissions (i.e. executable by user)
        if (access(full_path, X_OK) == 0) {
            free(cpPath);
            return full_path;
        }
        free(full_path);
        // Take next directory from $PATH environment variable & repeat
        dir = strtok(NULL, ":");
    }
    free(cpPath);
    return NULL;
}



// Implementation of Redirection
// Check for < and > and remove characters from args, save output or input files
static int checkRedirection(char **argv, char **fileIn, char **fileOut) {
    *fileIn = NULL;
    *fileOut = NULL;

    int i = 0;
    for(int j = 0; argv[j] != NULL; j++){

        // input redirection
        if(strcmp(argv[j], "<") == 0){
            
            if(argv[j + 1] == NULL) {
                perror("Error: Missing filename after '<'");
                return -1; // no arg after <
            }

            *fileIn = argv[j+1]; // take filename
            j++;
            continue; 
        
        // output redirection
        } else if (strcmp(argv[j], ">") == 0) {
            
            if(argv[j + 1] == NULL) {
                perror("Error: Missing filename after '>'");
                return -1; // no arg after >
            }

            *fileOut = argv[j + 1]; // take output filename
            j++;
            continue;
        } else {    // current token neither < or >
            argv[i++] = argv[j];
        }
    }
    argv[i] = NULL;
    return 0;
}



// Pipe function (based on psuedocode help)
// argument is full cmd line
void run_pipe(char *line) {
    char *processes[50]; // 50 process buffer
    int n = 0;
    char *tok = strtok(line, "|");

    // fill processes array with individual commands to each process
    while (tok != NULL){
        processes[n++] = tok;
        tok = strtok(NULL, "|");
    }

    // 1. create array pipe_arr
    int pipe_arr[50][2]; // 50 buffer, 2 file descriptors, [i][0] = read end, [i][1] = write end

    for(int i = 0; i < n-1; i++) {
        if(pipe(pipe_arr[i]) < 0){ // creating pipe failed
            perror("pipe");
            exit(1);
        }
    }

    // 2. Use a for loop to fork() the n child processes
    for (int i = 0; i < n; i++){

        // * Use of fork
        pid_t pid = fork();
        if(pid == 0){ // pid = 0 is child process

            // 3. for every index i change stdin to point to read end pipe i - 1 and stdout to write end pipe i
            if(i > 0){ // not the first command -> replace stdin with prev. read end
                dup2(pipe_arr[i-1][0], 0);
            } if (i < n - 1){ // not last command -> replace stdout with next write end
                dup2(pipe_arr[i][1], 1);
            } 
            
            // 4. Close all pipe FDs to prevent process hanging
            for (int j = 0; j < n - 1; j++){
                close(pipe_arr[j][0]);
                close(pipe_arr[j][1]);
            }

            // execute piped commands (leading space fix error)
            // * supplied parser code
            char **argv = parse(processes[i], " \t\n");
             
            // use previous path execute frm function
            char *program;
            if(strchr(argv[0], '/')){
                program = strdup(argv[0]);
            } else {
                program = path_search(argv[0]);
            }

            if(!program){
                fputs("Error: Program not found\n", stdout);
                _exit(1);
            }
            
            // * Use of execv()
            execv(program, argv);

            // If execv fails
            perror(program);
            free(program);
            _exit(1);
            // END CHILD SECTION
        }
    }
    // 5. Close all parent FDs not made use of
    for(int i = 0; i < n - 1; i++){
        close(pipe_arr[i][0]);
        close(pipe_arr[i][1]);
    }
    // wait child processes to finish (return shell after all processes complete)
    for(int i = 0; i < n; i++){
        int status;
        wait(&status);
    }
}



// Help Built-in Function: Explains builtin commands of shell
int helpFunc(char **argv){ 
    if(argv[1] == NULL){
        fputs("help: Display builtin commands; commands that can be executed within the running shell's process.\n", stdout);
        fputs("  Builtin Commands: \n", stdout);
        fputs("    help, exit, pwd, cd, wait\n", stdout);
        fputs("For more information on each command, enter 'help [argument]'\n", stdout);
        return 0;
    } 

    const char *arg = argv[1];
    if(strcmp(arg, "exit") == 0){
        fputs("exit - exit the shell\n", stdout);
    } else if(strcmp(arg, "pwd") == 0){
        fputs("pwd - print working directory\n", stdout);
    } else if (strcmp(arg, "cd") == 0) {
        fputs("cd [dir] - change directory; without arguments goes to home directory \n", stdout);
    } else if(strcmp(arg, "wait") == 0) {
        fputs("wait - waits until all background jobs have terminated before returning to the prompt\n", stdout);
    } else {
        fputs("error: command not found\n", stdout);
        return 1;
    }
    return 0; 
}



// Pwd built-in function: prints the working directory of user into shell
int pwdFunc(){

    char pwd[1000];
    fputs(getcwd(pwd, sizeof(pwd)), stdout);
    fputs("\n", stdout);
    return 0; 
}



// Cd built-in function: changes directory, either home or to specified directory
int cdFunc(char **argv){ 
    if(argv[1] == NULL) {
        chdir(getenv("HOME"));
    } else {
        chdir(argv[1]);
    }
    return 0; 
}





// Deliverable #2
/*
     Program execution from shell with full program path
        proper use of supplied parser code
        correct use of fork
        correct use of execv
     Program execution from shell without explicit path execution
        proper use of information provided by the PATH environment variable

*/

// Deliverable #3
/*
    Implementation of Redirection 
        correct redirection of stdout
            [process name] > [file]
        correct redirection of stdin
            [process name] < [file]
        commandline processing of redirection of stdin and stdout
            *You do not need to support redirection for shell built-in commands. 
            *You do not need to support stderr redirection or appending to files 
            *You can assume that there will always be spaces around special characters < and >
    Implementation of pipe[|]
    
*/

// Deliverable #4
/*
    Implementation of indefinite pipe commands on one commandline
    Implementation of running a program in the background
    Implementation of wait built-in command
        Update help command/run_builtins?
*/

/*
    Functions to know:
    strcspn - searches for the first occurrence in a string of any of the specified characters and returns the length of the string up to that pt.
    strdup - duplicates a string & dynamically allocates memory for new string 
    strcmp - compare two strings lexicographically
    strchr - locates the first occurrence of a given character within a string
    getenv - retrieve the value of an environment variable
    strtok - break string into sequence of smaller strings (tokens) based on delimiter characters
    snprintf - print specific string until specific length in specific format

    O_RDONLY - open for read only (self explanitory)
    perror() - standard library function used to print a descriptive error message to the standard error stream (stderr)
    dup2() - duplicates an existing file descriptor to a specified new file descriptor
    fd = open("file", O_WRONLY | O_CREAT | O_TRUNC, 0644);  - 
*/