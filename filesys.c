// main filesystem

#include "filesys.h"
#include "disk.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

    // Define layout
    boot.fat_start   = 1;      // FAT begins block 1
    boot.fat_blocks  = 3;      // 3 FAT blocks
    boot.root_start  = 4;      // root directory start
    boot.root_blocks = 1;
    boot.data_start  = 5;      // 1st data in block 5
    boot.data_blocks = 4096;   // number of data blocks in FAT


    // write to disk
    /* | boot |  FAT  | root |   data region   |
           0     1 2 3    4         ---->
    */ 

    char blockbuf[BLOCK_SIZE];

    memset(blockbuf, 0, BLOCK_SIZE);
    memcpy(blockbuf, &boot, sizeof(BootSec));
    block_write(0, blockbuf);  // block 0-1

    // write fat blocks 1-3
    for(int i = 0; i < boot.fat_blocks; i++){
        memset(blockbuf, 0, BLOCK_SIZE);
        memcpy(blockbuf, ((char*)&fat) + (i * BLOCK_SIZE), BLOCK_SIZE);
        block_write(boot.fat_start + i, blockbuf);   // block 1-3
    }
    
    memset(blockbuf, 0, BLOCK_SIZE);
    memcpy(blockbuf, &root, sizeof(RootDir));
    block_write(boot.root_start, blockbuf);  // block 4-5
    
    close_disk();
    return 0;
}

int mount_fs(char *disk_name) {
    if(open_disk(disk_name) < 0) { return -1; }

    char blockbuf[BLOCK_SIZE];

    // load filesystem info into memory
    block_read(0, blockbuf);
    memcpy(&boot, blockbuf, sizeof(BootSec));

    for(int i = 0; i < 3; i++){
        block_read(1 + i, blockbuf);
        memcpy(((char *)&fat) + (i * BLOCK_SIZE), blockbuf, BLOCK_SIZE);
    }
    
    block_read(4, blockbuf);
    memcpy(&root, blockbuf, sizeof(RootDir));

    // memset() - fill block of memory with a byte value ---> initialize fd_used to 0(instead of a loop)
    memset(fd_used, 0, sizeof(fd_used));
    memset(fd_table, 0, sizeof(fd_table));

    return 0;
}

int unmount_fs(char *disk_name) {
    char blockbuf[BLOCK_SIZE];

    // write back all meta-information back on disk (persistently reflects all changes made)
    memset(blockbuf, 0, BLOCK_SIZE);
    memcpy(blockbuf, &boot, sizeof(BootSec));
    block_write(0, blockbuf);

    for(int i = 0; i < 3; i++){
        memset(blockbuf, 0, BLOCK_SIZE);
        memcpy(blockbuf, ((char *)&fat) + (i * BLOCK_SIZE), BLOCK_SIZE);
        block_write(1 + i, blockbuf);
    }
    
    memset(blockbuf, 0, BLOCK_SIZE);
    memcpy(blockbuf, &root, sizeof(RootDir));
    block_write(4, blockbuf);

    if (close_disk() < 0) { return -1; }
    return 0;
}

// FIX METADATA PRINT
void add_metadata() {
    char blockbuf[BLOCK_SIZE];

    // boot block always block 0
    memset(blockbuf, 0, BLOCK_SIZE);
    memcpy(blockbuf, &boot, sizeof(BootSec));
    block_write(0, blockbuf);

    // FAT blocks
    for(int i = 0; i < boot.fat_blocks; i++){
        memset(blockbuf, 0, BLOCK_SIZE);
        memcpy(blockbuf, ((char *)&fat) + (i * BLOCK_SIZE), BLOCK_SIZE);
        block_write(boot.fat_start + i, blockbuf);
    }

    // Root directory block
    memset(blockbuf, 0, BLOCK_SIZE);
    memcpy(blockbuf, &root, sizeof(RootDir));
    block_write(boot.root_start, blockbuf);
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
    add_metadata();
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
    add_metadata();
    return 0;
}


// helper for read -> find starting block
int find_block_offset(int head, int offset){
    int block_offset = offset / BLOCK_SIZE;

    int curr = head;
    for(int i = 0; i < block_offset; i++) { //skip # blocks of offset and return where we're starting
        if (curr == 0xFFF) { return -1; }  // Past EOF 
        curr = fat.table[curr];            // move to next block 
    }
    return curr;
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
    int readRemaining = byteRemain;
    if(nbyte < byteRemain){ readRemaining = nbyte; } // if num bytes to read less than remaining bytes read that much, otherwise read remaining bytes

    char temp_buff[BLOCK_SIZE]; // Data block by block
    size_t totalRead = 0;


    int curr = find_block_offset(d->head_block, fd->offset); // find starting block
    int block_offset = fd->offset % BLOCK_SIZE;              // in-block offset (ex. 5000 % 4096 = 904)

    while(readRemaining > 0 && curr != -1){ 
        int disk_block = boot.data_start + curr;
        
        block_read(disk_block, temp_buff); // load 4096 byte block into temp buffer
        size_t leftOnBlock = BLOCK_SIZE - block_offset; // So if we start at ex offset 904, there's 3192 left in this block
        if(leftOnBlock > readRemaining) {               // Then, if 3192 is > than the read left, set bytes left to read on block to the remaining amount of bytes to read (instead of all left)
            leftOnBlock = readRemaining;
        }

        memcpy((char*)buf + totalRead, temp_buff + block_offset, leftOnBlock); // To: *buf (char* buf + totalRead), from: temp buffer + block offset, # bytes

        // Update counters
        totalRead = totalRead + leftOnBlock;
        readRemaining = readRemaining - leftOnBlock;

        block_offset = 0; // reset block offset bc following blocks will start at start of block (bc 1st one had offset)
        curr = fat.table[curr];
    }
    fd->offset += totalRead;    // * The read function implicitly increments the file pointer by the number of bytes that were actually read

    return totalRead;
}

// helper for write -> find free block in FAT (0x000) & mark allocated
int allocate(){
    for(int i = 0; i < boot.data_blocks; i++){
        if(fat.table[i] == 0x000){
            fat.table[i] = 0xFFF;
            return i;
        }
    }
    return -1; // none free
}

int fs_write(int fildes, void *buf, size_t nbyte) {
    // number invalid or fd is not open/used already
    if (fildes < 0 || fildes >= 32 || !fd_used[fildes]) { return -1; }

    FileDes *fd = &fd_table[fildes]; // copy prev func
    int index = find_file(fd->filename);
    if (index < 0) { return -1; }

    DirEntry *d = &root.files[index];

    if(d->head_block == -1) { // empty file
        int b = allocate(); // find 1st empty
        if (b < 0) { return 0; } // no empty blocks -> when writing to a full disk, the function returns zero
        d->head_block = b; 
        fat.table[b] = 0xFFF;  // end of chain
    }
    
    // set up counters of progress like read
    size_t totalWritten = 0;
    size_t writeRemaining = nbyte;

    // temp buffer -> copy read
    int curr = find_block_offset(d->head_block, fd->offset); // find starting block
    int block_offset = fd->offset % BLOCK_SIZE;              // in-block offset (ex. 5000 % 4096 = 904)

    if (curr == -1){ // * (-1 -> past current size) -> When the function attempts to write past the end of the file, the file is automatically extended to hold the additional bytes
        int last = d->head_block;
        while(last != 0xFFF){           // find last block in chain
            last = fat.table[last];
        }
        int new_block = allocate();
        if(new_block < 0) { return totalWritten; } // disk is full, no empty
        fat.table[last] = new_block;    // add new block to FAT chain
        curr = new_block;               // write at new block (starting no offset (full block))
        block_offset = 0;
    }

    char temp_buff[BLOCK_SIZE]; // Data block by block (also from read)

    while(writeRemaining > 0){
        int disk_block = boot.data_start + curr;
        block_read(disk_block, temp_buff); // load 4096 byte block into temp buffer

        size_t leftOnBlock = BLOCK_SIZE - block_offset; // So if we start at ex offset 904, there's 3192 left in this block
        if(leftOnBlock > writeRemaining) {               // Then, if 3192 is > than the read left, set bytes left to read on block to the remaining amount of bytes to read (instead of all left)
            leftOnBlock = writeRemaining;
        }

        memcpy(temp_buff + block_offset, (char*)buf + totalWritten, leftOnBlock); // reverse from read
        block_write(disk_block, temp_buff);

        // Update counters
        totalWritten = totalWritten + leftOnBlock;
        writeRemaining = writeRemaining - leftOnBlock;

        block_offset = 0; // reset block offset bc following blocks will start at start of block (bc 1st one had offset)
        if(writeRemaining > 0) { // still more to be written -> get next block
            if(fat.table[curr] == 0xFFF){ // next full, find free block
                int new_block = allocate();
                if(new_block < 0) { break; } // none empty, disk full
                fat.table[curr] = new_block;
            }
            curr = fat.table[curr]; 
        }
    }
    fd->offset += totalWritten;     // * The write function implicitly increments the file pointer by the number of bytes that were actually written
    if(fd->offset > d->size){       // update metadata
        d->size = fd->offset;
    }

    add_metadata();
    return totalWritten;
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

    FileDes *fd = &fd_table[fildes];
    int index = find_file(fd->filename);
    if (index < 0) { return -1; }

    DirEntry *d = &root.files[index];
    if (length > d->size){ return -1; } // * Failure if the requested length is larger than the file size.

    if(length == 0){ // * If the file was previously larger than this new size, the extra data is lost and the corresponding data blocks on disk (if any) must be freed
        
        int curr = d->head_block;                               // free fat chain(prev func)
        while(curr != 0xFFF){ // current not end of file
            int next = fat.table[curr]; // entry points to next file in chain
            fat.table[curr] = 0x000;    // set free
            curr = next;
        }

        d->head_block = -1; // no data blocks
        d->size = 0;
        fd->offset = 0;
        return 0;
    }
    int curr = find_block_offset(d->head_block, length); // new EOF
    int block_offset = length % BLOCK_SIZE;              // byte offset of EOF in block

    int next = fat.table[curr];
    fat.table[curr] = 0xFFF; // MARK EOF

    if(next != 0xFFF){  // free what's after current
        int delete = next;                               // free fat chain(prev func)
        while(delete != 0xFFF){ // current not end of file
            int next_block = fat.table[delete]; // entry points to next file in chain
            fat.table[delete] = 0x000;    // set free
            delete = next_block;
        }
    }

    d->size = length;           // update metadata
    if (fd->offset > length){
        fd->offset = length;
    }
        
    add_metadata();
    return 0;
}

// add for demo
void fs_list(){
    puts("Directory contents:");
    for(int i = 0; i < root.fileCount; i++){
        printf("File #%d: Name = %s, size = %d, head_block = %d\n", i, root.files[i].filename, root.files[i].size, root.files[i].head_block);
    }
}
