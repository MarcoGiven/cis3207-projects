// main filesystem

#include "filesys.h"
#include "disk.h"

#include <stdio.h>
#include <stdlib.h>

static BootSec boot;
static FAT fat;
static RootDir root; 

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