#include <stdint.h>


struct inode_cache {
    uint8_t *cache;
    uint32_t top_idx;
    uint32_t bottom_idx;
    uint32_t block_num;
};

/* Read a inode  returns 0 on succes */
int get_inode(struct newfs *fs , uint32_t inode_number, struct fs_inode *ino);

/* Write to a inode * return 0 on sucess */
int update_inode(struct newfs *fs, struct fs_inode *ino, uint32_t inode_number);

/* allocate a free inode  returns -1 on failure else the allocated inode*/
uint32_t allocate_inode(struct newfs *fs);

/* deallocate a inode returns 0 on succes */
int deallocate_inode(struct newfs *fs, uint32_t inode_number);
void flush_inode_cache(struct newfs *fs);
