#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include "helpers.h"

int is_builtin(const char *cmd);
int run_builtin(char **argv);
int run_external(char **argv);
int helpFunc(char **argv);
int pwdFunc();
int cdFunc(char **argv);
char *path_search(const char *cmd);
static int checkRedirection(char **argv, char **fileIn, char **fileOut);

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


        char *line = strdup(buffer);

        // if not builtin, add exec here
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

// check if its a builtin or not 
int is_builtin(const char *cmd) {
    if(strcmp(cmd, "help") == 0){ return 1; }
    if(strcmp(cmd, "exit") == 0){ return 1; }
    if(strcmp(cmd, "pwd") == 0){ return 1; }
    if(strcmp(cmd, "cd") == 0){ return 1; }
    return false;
}

// call function based on input
int run_builtin(char **argv) {
    const char *cmd = argv[0];
    
    if(strcmp(cmd, "help") == 0){
        helpFunc(argv);
    } else if (strcmp(cmd, "exit") == 0){
        exit(0);
    } else if(strcmp(cmd, "pwd") == 0) {
        pwdFunc();
    } else if (strcmp(cmd, "cd") == 0) {
        cdFunc(argv);
    }
    return 0;
}

// Run external program 
int run_external(char **argv){
    if(!argv) {    return 1; }

    // Check for redirection

    

    char *program;
    if(strchr(argv[0], '/')){
        // Use path as is (execute with full program path)
        program = strdup(argv[0]);
    } else {
        // Without explicit path -> search directories in PATH environment variable
        program = path_search(argv[0]);
    }

    if(!program){
        fputs("Error: Program not found\n", stdout);
        return 1;
    }

    pid_t p = fork();
    if (p < 0){
        perror("Fork failed");
        free(program);
        return 1;

    // return 0 = child process
    } else if (p == 0){
        execv(program, argv);

        // if execv fail
        perror(program);
        _exit(1); // terminate immediately (Different from exit() ? )
        
    // return non-zero = in the parent process (shell)
    } else {
        int status = 0;
        if(waitpid(p, &status, 0) < 0){ // wait until child finishes & print error - avoid ZOMBIE process (new prompt b4 child finish)
            perror("waitpid");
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
static int checkRedirection(char **argv, char **fileIn, char **fileOut) {
    *fileIn = NULL;
    *fileOut = NULL;
    return 0;
}


// Help Built-in Function: Explains builtin commands of shell
int helpFunc(char **argv){ 
    if(argv[1] == NULL){
        fputs("help: Display builtin commands; commands that can be executed within the running shell's process.\n", stdout);
        fputs("  Builtin Commands: \n", stdout);
        fputs("    help, exit, pwd, cd\n", stdout);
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

/*
    Functions to know:
    strcspn - searches for the first occurrence in a string of any of the specified characters and returns the length of the string up to that pt.
    strdup - duplicates a string & dynamically allocates memory for new string 
    strcmp - compare two strings lexicographically
    strchr - locates the first occurrence of a given character within a string
    getenv - retrieve the value of an environment variable
    strtok - break string into sequence of smaller strings (tokens) based on delimiter characters
    snprintf - print specific string until specific length in specific format

*/