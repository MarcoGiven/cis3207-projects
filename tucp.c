#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>


// Check is path is a directory
int is_directory(const char *path){
    struct stat sb;
    return (stat(path, &sb) == 0 && S_ISDIR(sb.st_mode));
}


int main(int argc, char *argv[]) {
    if(argc != 3) {
        return 1; // Error: Not enough args 
    }

    FILE *source = fopen(argv[1], "rb");
    if(source == NULL) {
        return 1; // Error: Can't open source file
    } 

    FILE *dest = fopen(argv[2], "wb");
    if(dest == NULL) {
        fclose(source);
        return 1; // Error: Can't open destination file
    }

    // Is Destination a directory
    if(is_directory(argv[2])) {
        

    // Not a directory, must have 3 args, (source, dest)
    } else if (argc == 3) {{
        while( ){
         
        }
    }


}
