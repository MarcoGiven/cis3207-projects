#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>


// Check is path is a directory
int is_directory(const char *path){
    struct stat sb;
    return (stat(path, &sb) == 0 && S_ISDIR(sb.st_mode));
}


int main(int argc, char *argv[]) {
    
    // Not enough arguments
    if (argc < 3) {
        fprintf(stderr, "Error: Not enough arguments.\n");  // stderr is standard error stream
        return -1; 

    } else if (argc == 3) {
        // There are 2 arguments (source, destination)
        FILE* source = fopen(argv[1], "rb");
        if (source == NULL) {
            fprintf(stderr, "Error: Source file could not be opened.\n");
            return -1;
        }    

        // Check if last argument is a directory
        if (is_directory(argv[2])) {
            // ex: ./tucp source.txt or ./tucp /path/to/source.txt
            const char *source_filename = strrchr(argv[1], '/'); // strrchr() locate 1st occurrence of char in string
            if (source_filename) {
                source_filename++; // Move past the '/' character
            } else {
                source_filename = argv[1]; // No '/' found, use the whole string
                // ... (handle copying single file to the directory) ...


            }
            

        } else {
            // ex: ./tucp source.txt destination.txt -> copy contents of source to destination
            char buffer[1024]; // Buffer for file copy - 1KB
            size_t bytes;
            while ((bytes = fread(buffer, 1, sizeof(buffer), source)) > 0) {
                fwrite(buffer, 1, bytes, dest);
            }
            fclose(source);
            fclose(dest);
            return 0;
        }

    } else if (argc > 3){
        // There are more than 2 arguments (source1, source2, ..., destination)
        
        // Check if last argument is a directory
        if (!is_directory(argv[argc - 1])) {
            fprintf(stderr, "Error: Last argument must be a directory when copying multiple files.\n");
            return -1;
        } else {
            // ... (handle copying multiple files to the directory)
        }    
    }
}



/*  PSUEDOCODE/ASSIGNMENT DETAILS:
 *   Given: 
 *    1. Input: ./tucp [source file] [destination file OR directory] 
 *    2. Input: ./tucp [source file1] [source file2] ... [source fileN] [destination directory] 
 *
 *    - * Int main(int argc, char *argv[]): 
 *          ARGC = number of arguments in command line. 
 *          ARGV = array of all elements in the command line. (argv[0] = ./tucp, argv[1] = source file, argv[2] = destination file/directory, etc. )
 *    - Input Checks:
 *      1. If ARGC < 3, return error (not enough args)
 *      2. If ARGC == 3, check if argv[2] is a directory (destination/last argument))
 *      3. If ARGC > 3, check if argv[ARGC-1] is a directory (destination/last argument))
 *      4. File opening checks (if file exists, if file can be opened, etc.)
 *    
 *
 */
