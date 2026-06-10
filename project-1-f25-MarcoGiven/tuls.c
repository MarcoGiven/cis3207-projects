#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>

// Check is path is a directory
int is_directory(const char *path){
    struct stat sb;
    return (stat(path, &sb) == 0 && S_ISDIR(sb.st_mode));
}

int main(int argc, char *argv[]) {
    if(argc < 1){
        fprintf(stderr, "Error: Not enough arguments.\n");
        return -1;
    } else if (argc == 2){
        if (is_directory(argv[1])) {
            FILE* direct = fopen(argv[1], "rb");
            if (direct == NULL) {
                fprintf(stderr, "Error: Source file could not be opened.\n");
                return -1;
            }
            
            
        } else {
            fprintf(stderr, "Error: Argument must be a directory.\n");
            return -1; 
        }
    } else {
        
    }
    
}

/*
    1. if argc < 1, return error (not enough args)
    2. if argc == 2, check if argv[1] is a directory

*/