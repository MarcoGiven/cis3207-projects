// main filesystem

#include "filesys.h"
#include "disk.h"

#include <stdio.h>
#include <stdlib.h>

static BootSec boot;
static FAT fat;
static RootDir root; 
static FileDes fd_table[32];
static int fd_used[32];         // array tells if each file descriptor val is either used or not used

// File System Management Functions
int make_fs(char *disk_name){
    // create and open disk
    if(make_disk(disk_name) < 0) { return -1; }
    if(open_disk(disk_name) < 0) { return -1; }

    // Initialize sections of filesystem
    memset(&boot, 0, sizeof(BootSec));
    memset(&fat, 0, sizeof(FAT));
    memset(&root, 0, sizeof(RootDir));

    // write to disk
    /* | boot |  FAT  | root |   data region   |
           0     1 2 3    4         ---->
    */ 
    write_block(0, &boot);  // block 0-1
    write_block(1, &fat);   // block 1-3
    write_block(4, &root);  // block 4-5
    
    close_disk();
    return 0;
}

int mount_fs(char *disk_name) {
    if(open_disk(disk_name) < 0) { return -1; }

    // load filesystem info into memory
    read_block(0, &boot);
    read_block(1, &fat);
    read_block(4, &root);

    // memset() - fill block of memory with a byte value ---> initialize fd_used to 0(instead of a loop)
    memset(fd_used, 0, sizeof(fd_used));
    memset(fd_table, 0, sizeof(fd_table));

    return 0;
}

int unmount_fs(char *disk_name) {
    
    // write back all meta-information back on disk (persistently reflects all changes made)
    write_block(0, &boot);
    write_block(1, &fat);
    write_block(4, &root);

    if (close_disk() < 0) { return -1; }
    return 0;
}

// Loop through Root Directory files[] array until files[i] name == looking for name ---> returns index of that file
int find_file(const char *name){
    for(int i = 0; i < root.fileCount; i++){
        if(strcmp(root.files[i].filename, name) == 0){ return i; }
    }
    return -1;
}

// Loop all fds and return when it finds a free one
int find_freeFD(){
    for(int i = 0; i < 32; i++){
        if(!fd_used[i]){ return i; }
    }
    return -1;
}

int is_open(const char *name){
    for(int i = 0; i < 32; i++){
        // if fd is being used AND it's name matches the name --> (returns 1-true) file must be open
        if(fd_used[i] && strcmp(fd_table[i].filename, name) == 0){
            return -1;
        }
    }
    return 0;
}

int fs_open(char *name){

    // * It is a failure when the file with name cannot be found 
    if ((find_file(name)) < 0) { return -1; }

    // loop fds 0-31 and checks if it's free or not; if free return the # that's free
    int fd = find_freeFD();
    if(fd < 0){ return -1; }

    // Update values in file descriptor table for 
    fd_used[fd] = 1;                // (1) used = true
    fd_table[fd].ID = fd;
    fd_table[fd].offset = 0;        // * When a file is opened, the file offset (seek pointer) is set to 0 (the beginning of the file)
    strcpy(fd_table[fd].filename, name);

    
    return fd;                      // * file descriptor corresponding to this file is returned to the calling function
}

int fs_close(int fildes) {
    // number invalid or fd is not open/used already
    if (fildes < 0 || fildes >= 32 || !fd_used[fildes]) { return -1; }

    fd_used[fildes] = 0;        // set to un-used
    memset(&fd_table[fildes], 0, sizeof(FileDes)); // wipes all struct values for that entry (id, offset, filename)
    return 0;
}

int fs_create(char *name){
    // filename too long OR file already exists under that name OR already max number of files in directory
    if(strlen(name) > 15 || find_file(name) >= 0 || root.fileCount >= 64) { return -1; }

    // create a directory entry for file
    DirEntry *d = &root.files[root.fileCount];

    // fill entry's filename; no data = head(-1), size(0)
    strcpy(d->filename, name);
    d->head_block = -1;
    d->size = 0;        // The file is initially empty

    root.fileCount++;
    return 0;
}

int fs_delete(char *name){
    int index = find_file(name);
    if(index < 0 || is_open(name)) { return -1; } // *The file that is being deleted must not be open. That is, there cannot be any open file descriptor that refers to the file name

    DirEntry *d = &root.files[index];

    // free all data blocks
    if(d->head_block != -1) { // (head == -1) = no data
        int curr = d->head_block;
        while(curr != 0xFFF){ // current not end of file
            int next = fat.table[curr]; // entry points to next file in chain
            fat.table[curr] = 0x000;    // set free
            curr = next;
        }

    }

    // remove entry
    for(int i = index; i < root.fileCount - 1; i++){ // shift all entries after this one down by 1
        root.files[i] = root.files[i + 1];
    } 

    
    root.fileCount--;
    memset(&root.files[root.fileCount], 0, sizeof(DirEntry)); // Clear unused space
    return 0;
}

int fs_read(int fildes, void *buf, size_t nbyte){
    // number invalid or fd is not open/used already
    if (fildes < 0 || fildes >= 32 || !fd_used[fildes]) { return -1; }

    FileDes *fd = &fd_table[fildes];
    int index = find_file(fd->filename);
    if (index < 0) { return -1; }

    DirEntry *d = &root.files[index];

    // * When trying to read while the file pointer is at the end of the file, the function returns zero (currently at or past last byte)
    if(fd->offset >= d->size) { return 0; }

    size_t byteRemain = d->size - fd->offset;
    int read = byteRemain;
    if(nbyte < byteRemain){ read = nbyte; } // if num bytes to read less than remaining bytes read that much, otherwise read remaining bytes

    //finish

    return 0;
}

int fs_write(int fildes, void *buf, size_t nbyte) {
    // number invalid or fd is not open/used already
    if (fildes < 0 || fildes >= 32 || !fd_used[fildes]) { return -1; }

 
    //finish

    return 0;
}

int fs_get_filesize(int fildes){
    // number invalid or fd is not open/used already
    if (fildes < 0 || fildes >= 32 || !fd_used[fildes]) { return -1; }

    int index = find_file(fd_table[fildes].filename);
    if (index < 0) { return -1; }

    return root.files[index].size;
}

int fs_lseek(int fildes, off_t offset) {
    // number invalid or fd is not open/used already
    if (fildes < 0 || fildes >= 32 || !fd_used[fildes]) { return -1; }
    
    int index = find_file(fd_table[fildes].filename);
    if (index < 0) { return -1; }

    if( offset < 0 || offset > root.files[index].size){ return -1; } // *Error when the requested offset is larger than the file size, or when offset is less than zero --  It is an error to set the file pointer beyond the end of the file

    fd_table[fildes].offset = offset; // sets the file pointer associated with the file descriptor fildes to the argument offset
    return 0;
}

int fs_truncate(int fildes, off_t length) {
    // number invalid or fd is not open/used already
    if (fildes < 0 || fildes >= 32 || !fd_used[fildes]) { return -1; }

    int index = find_file(fd_table[fildes].filename);
    if (index < 0) { return -1; }

    DirEntry *d = &root.files[index];
    if (length > d->size){ return -1; } // * Failure if the requested length is larger than the file size.

    // finish

    return 0;
}
