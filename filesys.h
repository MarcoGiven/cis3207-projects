// header for filesystem - for data structs

#include "disk.h"
#include <stddef.h>
#include <sys/types.h>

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
void add_metadata();

// filesystem calls
int fs_open(char *name);
int fs_close(int fildes);

int fs_create(char *name);
int fs_delete(char *name);

int fs_read(int fildes, void *buf, size_t nbyte);
int fs_write(int fildes, void *buf, size_t nbyte);

int fs_get_filesize(int fildes);
int fs_lseek(int fildes, off_t offset);
int fs_truncate(int fildes, off_t length);
void fs_list();

