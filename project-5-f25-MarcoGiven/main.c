/* TEST PROGRAM */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "filesys.h"

int main() {

    // Make_fs and mount_fs for initializing filesystem
    // * Create a disk volume
    puts("a) Creating Disk Volume");
    if(make_fs("sample.disk") < 0) { return 1; }

    puts("Mounting Filesystem");
    if(mount_fs("sample.disk") < 0) { return 1; }


    // * Create a file
    puts("b) Creating a file 'file1.txt' ");
    if(fs_create("file1.txt") < 0) { return 1; }

    // * Open and Write data to the created file; then close the file
    puts("c) Opening and writing to file");
    int fd = fs_open("file1.txt");
    if (fd < 0) { return 1; }

    const char *text = "Test chunk of text for reading and writing.";
    int bytesWritten = fs_write(fd, (void *)text, strlen(text));
    printf("Wrote %d bytes\n ", bytesWritten);
    fs_close(fd);

    // * Another thread or process should be able to open the file and read data from various locations (blocks) in the file and compare those data to what was previous written.
    puts("d) Reading file with second thread/process");
    int fd2 = fs_open("file1.txt");
    if (fd2 < 0) { return 1; }

    char buf[256];
    memset(buf, 0, sizeof(buf));
    fs_lseek(fd2, 20); // read from offset 20
    int read2 = fs_read(fd2, buf, 20);
    printf("Read 20 bytes from offset 20: '%.*s'\n", read2, buf);


    // * Then this application should copy the file to a new file (different file name). When the copy is complete, the original file should be deleted.
    puts("e) Copying file to new file");
    if(fs_create("file2.txt") < 0){ return 1; }

    int fd_source = fs_open("file1.txt");
    int fd_destination = fs_open("file2.txt");
    if (fd_source < 0 || fd_destination < 0) { return 1; }

    fs_lseek(fd_source, 0);
    char copyBuffer[BLOCK_SIZE];
    int n;

    while((n = fs_read(fd_source, copyBuffer, BLOCK_SIZE)) > 0) {
        fs_write(fd_destination, copyBuffer, n);
    }

    fs_close(fd_source);
    fs_close(fd_destination);
    fs_close(fd);
    puts("Done copying");

    // NOW DELETE
    puts("Deleting original 'file1.txt");

    if(fs_delete("file1.txt") < 0) { return 1; }
    puts("'file1.txt' deleted");


    // * You should be able to show that the directory has been correctly updated and that space originally allocated to the deleted file has been returned to the file system.
    puts("i) New directory contents");
    fs_list();
    

    // Unmount system & close
    puts("Unmounting filesystem");
    unmount_fs("sample.disk");
    puts("Done.");
    return 0;
}





/* In addition to the file system implementation, you are to develop one or more small
applications to demonstrate the functionality of your file system. The applications
should include the following operations:
a) Create a disk volume
b) Create a file
c) Open and Write data to the created file; then close the file
d) Another thread or process should be able to open the file and read data from various
locations (blocks) in the file and compare those data to what was previous written.
e) Then this application should copy the file to a new file (different file name). When the
copy is complete, the original file should be deleted.
i) You should be able to show that the directory has been correctly updated and that space
originally allocated to the deleted file has been returned to the file system. */