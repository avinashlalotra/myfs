#include "newfs.h"
#include <stdio.h>
#include <stdlib.h> 
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>

#define INODES_PER_BLOCK (BLOCK_SIZE / INODE_SIZE)



int main(int argc, char **argv){
    
    if (argc < 2){

        fprintf(stderr,"Usage: createSB filename \n");
        exit(1);
    }

    int size = get_file_size(argv[1]);
    int total_blocks = size / BLOCK_SIZE;

    if (size < 0){
        fprintf(stderr, " Error obtaining the size of file \n Does itb\
            even exists ?? \
            Create with qemu-img create filename size ");
        return 1;
    }

    int fd = open(argv[1], O_RDWR );

    if (fd < 0){
        // errno set
        perror("writeSB: ");
        return 1;
    }


     /* zero entire image (block-by-block) */
    uint8_t *zero_block = calloc(1, BLOCK_SIZE);
    if (!zero_block){ perror("calloc"); close(fd); return 1; }

    for (int b = 0; b < total_blocks; ++b){
        if (write_block(fd, b, zero_block, BLOCK_SIZE) != 0){
            perror("write_block zero");
            free(zero_block);
            close(fd);
            return 1;
        }
    }


    /* build and write superblock (inside a full block) */
    struct fs_superblock sb = {
        .magic                   = MAGIC,
        .version                 = VERSION,
        .block_size              = BLOCK_SIZE,
        .block_count             = total_blocks,
        .inode_count             = MAX_INODES,
        .free_inodes             = MAX_INODES-1,
        .free_blocks             = total_blocks-(INODE_TABLE_START+NO_OF_INODE_TABLE_BLOCKS),
        .inode_bitmap_start      = INODE_BITMAP_START,
        .block_bitmap_start      = BLOCK_BITMAP_START,
        .inode_table_start       = INODE_TABLE_START,
        .data_block_start        = DATA_BLOCK_START,
        .root_inode              = ROOT_INODE_NUM,
        .fs_state                = 1
    };

    if (write_block(fd, 0, &sb, sizeof(sb)) != 0){
        perror("write superblock");
        free(zero_block);
        close(fd);
        return 1;
    }

    /* inode bitmap: one block, mark root inode allocated.
       If your inodes are 1-based, mark (ROOT_INODE_NUM - 1) */
    uint8_t inode_bitmap[BLOCK_SIZE];
    memset(inode_bitmap, 0, BLOCK_SIZE);
    setbit(inode_bitmap, ROOT_INODE_NUM - 1); /* canonical: bit 0 -> inode 1 */
    if (write_block(fd, INODE_BITMAP_START, inode_bitmap, BLOCK_SIZE) != 0){
        perror("write inode bitmap");
        free(zero_block);
        close(fd);
        return 1;
    }



    
     /* block bitmap: mark the first data block allocated (root dir).
       Canonical mapping: bitmap bit 0 -> DATA_BLOCK_START */
    uint8_t block_bitmap[BLOCK_SIZE];
    memset(block_bitmap, 0, BLOCK_SIZE);
    setbit(block_bitmap, 0); /* bit 0 => maps to DATA_BLOCK_START in allocation logic */
    if (write_block(fd, BLOCK_BITMAP_START, block_bitmap, BLOCK_SIZE) != 0){
        perror("write block bitmap");
        free(zero_block);
        close(fd);
        return 1;
    }

 /* prepare root inode */
    uint32_t now = (uint32_t)time(NULL);
    struct fs_inode root_inode;
    memset(&root_inode, 0, sizeof(root_inode));
    root_inode.mode  = MODE_DIR;
    root_inode.uid   = 0;
    root_inode.size  = BLOCK_SIZE;
    root_inode.links = 2;
    root_inode.atime = now;
    root_inode.mtime = now;
    root_inode.ctime = now;
    for (int i = 0; i < DIRECT_PTRS; ++i) root_inode.direct[i] = 0;
    root_inode.direct[0] = DATA_BLOCK_START; /* point to first data block */

    

    /* write root inode into inode table: compute block and offset */
    int inode_index = ROOT_INODE_NUM;
    int inode_tbl_block = INODE_TABLE_START + (inode_index / INODES_PER_BLOCK);
    int inode_offset_in_block = (inode_index % INODES_PER_BLOCK) * INODE_SIZE;

    
    /* read the inode-table block, modify the slot, write back */
    uint8_t inode_block_buf[BLOCK_SIZE];
    if (read_block(fd, inode_tbl_block, inode_block_buf) != 0){
        /* if read fails (shouldn't after zeroing), just use zeroed buffer */
        memset(inode_block_buf, 0, BLOCK_SIZE);
    }
    memcpy(inode_block_buf + inode_offset_in_block, &root_inode, sizeof(root_inode));
    if (write_block(fd, inode_tbl_block, inode_block_buf, BLOCK_SIZE) != 0){
        perror("write inode table block");
        free(zero_block);
        close(fd);
        return 1;
    }

    /* write root directory block (full block, zero-padded) */
    struct fs_dirent rootdir[2];
    memset(rootdir, 0, sizeof(rootdir));
    rootdir[0].inode = ROOT_INODE_NUM;
    strncpy(rootdir[0].name, ".", sizeof(rootdir[0].name) - 1);
    rootdir[1].inode = ROOT_INODE_NUM;
    strncpy(rootdir[1].name, "..", sizeof(rootdir[1].name) - 1);

    if (write_block(fd, DATA_BLOCK_START, rootdir, sizeof(rootdir)) != 0){
        perror("write root dir block");
        free(zero_block);
        close(fd);
        return 1;
    }

    free(zero_block);
    close(fd);
    return 0;

    close(fd);
}