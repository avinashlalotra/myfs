#include "newfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>


long get_file_size(const char *path){
    struct stat st;
    if ( stat(path,&st) !=0 ){
        return -1;
    }

    return st.st_size;
    
};

/* set a bit in a byte-addressable bitmap.
   bit 0 is the MSB of byte 0 if mask = 1 << (7 - b) is used (big-endian bit order).
 */
void setbit(uint8_t *bitmap, uint32_t bit_index){
    uint32_t byte = bit_index / 8;
    uint32_t b    = bit_index % 8;
    uint8_t mask  = 1u << (7 - b);
    bitmap[byte] |= mask;
};




/* write exactly one filesystem block (BLOCK_SIZE). The content buffer can be smaller;
   the block is zero-padded. Returns 0 on success, -1 on error. */
int write_block(int fd, int blocknum,const void *content, ssize_t content_size){
    uint8_t buf[BLOCK_SIZE];
    
    if (content_size > BLOCK_SIZE){ 
        content_size = BLOCK_SIZE;
        // TODO: write to next available  block in case of overflow
        fprintf(stderr,"newfs::Write_blocks() Unable to accomadate incoming data in 4K Buffer. Please Fix this \n");
        return -1;
    };

    memset(buf,0,BLOCK_SIZE);

    if (content && content_size > 0 ){
        memcpy(buf, content, content_size);
    }
    
    off_t off = (off_t) blocknum*BLOCK_SIZE;
    if ( lseek(fd, off, SEEK_SET) == (off_t) -1 ) { return -1;}

    ssize_t w = write(fd, buf, BLOCK_SIZE);
    if (w == BLOCK_SIZE) {
        return 0;}

    /* set I/O error on failure*/
    errno = EIO;
    return -1;

    };

/* read exactly one filesystem block (BLOCK_SIZE).
   Returns 0 on success, -1 on error. S
   dest buffer should be of size BLOCK_SIZE */
int read_block(int fd, int blocknum, void *dest){

    off_t off = (off_t) blocknum*BLOCK_SIZE;
    if ( lseek(fd, off, SEEK_SET) == (off_t) -1 ){ return -1;}
    ssize_t r = read(fd, dest, BLOCK_SIZE);
    if (r == BLOCK_SIZE) {
        return 0;}

    /* set I/O error on failure*/
    errno = EIO;
    return -1;
}



int Factorial(int n)
{
    return (n <= 1) ? 1 : n * Factorial(n-1);
}


int printinode(struct fs_inode *ino){
        if (!ino) return -1;
        printf("----------------Inode Info------------------------\n");
        printf("mode: 0%o\n", ino->mode);
        printf("uid: %u\n", ino->uid);
        printf("gid: %u\n", ino->gid);
        printf("links: %u\n", ino->links);
        printf("size: %u\n", ino->size);
        printf("atime: %u\n", ino->atime);
        printf("mtime: %u\n", ino->mtime);
        printf("ctime: %u\n", ino->ctime);
        for (int i = 0; i < 12; ++i)
            printf("direct[%d]: %u\n", i, ino->direct[i]);
        printf("indirect: %u\n", ino->indirect);
        printf("-------------------------------------------------\n");
        return 0;
}

