#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include "helpers.h"

int is_builtin(const char *cmd);
int run_builtin(char **argv);
int helpFunc(char **argv);
int pwdFunc();
int cdFunc(char **argv);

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
        if(!is_builtin(array[0])){
            continue;
        } else {
            run_builtin(array);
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