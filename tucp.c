#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>


// Check is path is a directory
int is_directory(const char *path){
    struct stat sb;
    return (stat(path, &sb) == 0 && S_ISDIR(sb.st_mode));
}


int main(int argc, char *argv[]) {
    
    // 1. If ARGC < 3, return error (not enough args)
    if (argc < 3) {
        fprintf(stderr, "Error: Not enough arguments.\n");  // stderr is standard error stream
        return -1; 

    // 2. If ARGC == 3, check if argv[2] is a directory (destination/last argument))
    } else if (argc == 3) {
        // There are 2 arguments (source, destination)
        FILE* source = fopen(argv[1], "rb");
        if (source == NULL) {
            fprintf(stderr, "Error: Source file could not be opened.\n");
            return -1;
        }    

        if (is_directory(argv[2])) {
            // ex: ./tucp source.txt or ./tucp /path/to/source.txt
            const char *source_filename = strrchr(argv[1], '/'); // strrchr() locate last occurrence of char in string
            if (source_filename) {
                source_filename++; // Move past the '/' character
            } else {
                source_filename = argv[1]; // No '/' found, use the whole string
            }

            // construct destination path
            char dest_path[1024];
            snprintf(dest_path, sizeof(dest_path), "%s/%s", argv[2], source_filename);

            // Open destination file for writing
            FILE* dest = fopen(dest_path, "wb");
            if (dest == NULL) {
                fprintf(stderr, "Error: Destination file could not be created.\n");
                fclose(source);
                return -1;
            }
            
            // Copy into destination file
            char buffer[1024];
            size_t bytes;
            while ((bytes = fread(buffer, 1, sizeof(buffer), source)) > 0) {
                fwrite(buffer, 1, bytes, dest);
            }
            fclose(source);
            fclose(dest);
            return 0;

        } else {

            // ex: ./tucp source.txt destination.txt -> copy contents of source to destination
            FILE* dest = fopen(argv[2], "wb");
            if (dest == NULL) {
                fprintf(stderr, "Error: Destination file could not be created.\n");
                fclose(source);
                return -1;
            }

            char buffer[1024]; // Buffer for file copy - 1KB
            size_t bytes;
            while ((bytes = fread(buffer, 1, sizeof(buffer), source)) > 0) {
                fwrite(buffer, 1, bytes, dest);
            }
            fclose(source);
            fclose(dest);
            return 0;
        }

    // 3. If ARGC > 3, check if argv[ARGC-1] is a directory (destination/last argument))
    } else if (argc > 3){
        // There are more than 2 arguments (source1, source2, ..., destination)
        
        if (!is_directory(argv[argc - 1])) {
            fprintf(stderr, "Error: Last argument must be a directory when copying multiple files.\n");
            return -1;
        } else {
            
            // handle copying multiple files to the directory
            for (int i = 1; i < argc - 1; i++) {
                const char *source_path = argv[i];
                const char *source_filename = strrchr(source_path, '/');
                if (source_filename) {
                    source_filename++; 
                } else {
                    source_filename = source_path; 
                }
                
                FILE* source = fopen(source_filename, "rb");
                if (source == NULL) {
                    fprintf(stderr, "Error: Source file %s could not be opened.\n", source_filename);
                    continue;
                }

                // construct destination path
                char dest_path[1024];
                snprintf(dest_path, sizeof(dest_path), "%s/%s", argv[argc -1], source_filename);
                FILE* dest = fopen(dest_path, "wb");
                if (dest == NULL) {
                    fprintf(stderr, "Error: Destination file %s could not be created.\n", dest_path);
                    fclose(source);
                    continue;
                }

                // Copy into destination file
                char buffer[1024];
                size_t bytes;
                while ((bytes = fread(buffer, 1, sizeof(buffer), source)) > 0) {
                    fwrite(buffer, 1, bytes, dest); 
                }
                fclose(source);
                fclose(dest);

            }
            return 0;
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
 *      TO RUN: gcc -Wall -Wextra -o tucp tucp.c
 *              ./tucp src.txt dest.txt              
 *              ./tucp src.txt /some/dir              
 *              ./tucp a.txt b.jpg c.pdf /some/dir   
 */
