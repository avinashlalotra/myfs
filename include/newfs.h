#ifndef NEWFS_H
#define NEWFS_H
#include <stdint.h>
#include <unistd.h>

#define MAGIC 0x143
#define VERSION 1

#define SUPERBLOCK 0
#define DIRECT_PTRS 12

/* R/W will be block wise*/
/* assumed them as power of 2 always*/
#define BLOCK_SIZE 4096
#define INODE_SIZE 128

/* This block Will store Inode bitmap */
#define INODE_BITMAP_START 1
#define INODE_BITMAP_END   1 
/* Max inodes will be equal to BLOCK_SIZE/sizeof(inode)*/
#define MAX_INODES 8*BLOCK_SIZE*(INODE_BITMAP_END-INODE_BITMAP_START+1)

/* This block will store block bitmap*/
#define BLOCK_BITMAP_START INODE_BITMAP_END+1
#define BLOCK_BITMAP_END   INODE_BITMAP_END+1
#define MAX_BLOCKS 8*BLOCK_SIZE*(BLOCK_BITMAP_END-BLOCK_BITMAP_START+1)

/* Inodes tables will store inodes */
#define INODE_TABLE_START BLOCK_BITMAP_END+1
#define NO_OF_INODE_TABLE_BLOCKS  (MAX_INODES*INODE_SIZE)/BLOCK_SIZE

/* Real data will be stored here */
#define DATA_BLOCK_START INODE_TABLE_START+NO_OF_INODE_TABLE_BLOCKS


#define ROOT_INODE_NUM 1
#define MODE_DIR 0x4000

/* filesystem superblock*/
struct fs_superblock {

    uint32_t magic; // identifies TFS
    uint32_t version; // fs format version

    uint32_t block_size;  // size of each block typically 4096
    uint32_t block_count; // disk_size / block_size
    uint32_t inode_count; // fixed count durng mkfs

    uint32_t free_inodes;
    uint32_t free_blocks;
    uint32_t inode_bitmap_start; // block index
    uint32_t block_bitmap_start; // block index
    uint32_t inode_table_start; // block index
    uint32_t data_block_start; // block index


    uint32_t root_inode;
    uint32_t fs_state; // 1 clean , 0 dirty

};

/* Inode used 128 bytes with padding*/
struct fs_inode {
    uint16_t mode;
    uint16_t uid;
    uint16_t gid;
    uint16_t links;
    uint32_t size;
    uint32_t atime;
    uint32_t mtime;
    uint32_t ctime;
    
    uint32_t indirect;
    uint32_t direct[DIRECT_PTRS];
    
    /** pad it to make it size 2^n 
    *   Now it has 76 so 
    *  Padded to 128 bytes */
    uint8_t pad[INODE_SIZE - ( sizeof(uint16_t)*4 + sizeof(uint32_t)*5 + DIRECT_PTRS*sizeof(uint32_t) )];
};


/** fs_dirent
 * @inode ( uint32_t) : inode num
 * @\name ( 28 bytes ): name of file
 */
struct fs_dirent {
    uint32_t inode;
    char name[28];   // fixed size
};




struct newfs {
    int fd;
    struct fs_superblock sb;
    struct inode_cache *inode_cach;
    struct hlist *inode_table;
    struct hlist *inode_bitmap;
    struct hlist *block_bitmap;
    struct hlist *rootfs;

};




/////////////////////
int Factorial(int n);
/// this is for tests.cpp


// Helper functions
long get_file_size(const char *path);
void setbit(uint8_t *ptr,uint32_t offset);
int write_block(int fd, int blocknum,const void *content, ssize_t content_size);
int read_block(int fd, int blocknum, void *dest);
int printinode(struct fs_inode* ino);

#endif