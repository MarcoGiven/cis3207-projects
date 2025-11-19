// header for filesystem - for data structs

#include "disk.h"

// First block on disk, stores information about location of other data structures (FAT, directory, and start of data blocks)
typedef struct {
    //(IN disk.h) int total_blocks;   // 8192 
    //(IN disk.h) int block_size;     // 4KB - (4x1024 = 4096)
    int fat_start;      
    int fat_blocks;    
    int root_start;     
    int root_blocks;
    int data_start;
    int data_blocks;    // 4096 reserved data blocks
} BootSec;

typedef struct {
    int table[4096]; // tracks 4096 blocks of DATA REGION ONLY (not Bootsec or root)
} FAT;

// Directory holds for each: file name, size, head (to list of corresponding data blocks)
typedef struct {
    char filename[16];  // 15 char + null terminator
    int head_block;
    int size;
} DirEntry;

typedef struct {
    DirEntry files[64];
    int fileCount;
} RootDir;

// * File descriptor structure
typedef struct {
    int ID;
    int offset; // seek pointer
    char filename[16];
} FileDes;

// * File System Management Functions
int make_fs(char *disk_name);
int mount_fs(char *disk_name);
int unmount_fs(char *disk_name);