#include <stdint.h>
#include <newfs.h>
#include <string.h>
#include <inode_service.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>


int get_inode(struct newfs *fs, uint32_t inode_number, struct fs_inode *ino){

    size_t offset;
    struct inode_cache *ptr = fs->inode_cach;

    if (!fs || !ino || inode_number == 0)
        return -1;

    /* first time caching */
    if (!ptr->cache) {
        ptr->cache = malloc(fs->sb.block_size);
        if (!ptr->cache)
            return -1;
    }


    /* Check if inode is in cache */
    if ( ptr->top_idx != 0 && inode_number >= ptr->top_idx && inode_number <= ptr->bottom_idx){
        offset = (size_t)(inode_number - ptr->top_idx);
        memcpy(ino, ptr->cache+offset*sizeof(*ino),sizeof(*ino));
        return 0;
    }

    

    /* If not in cache flush the cache and request new cache */
    /* sync the cache with disk */
    if (ptr->block_num != 0 && (fs->fd, ptr->block_num, ptr->cache, fs->sb.block_size) <0 ){
        perror("get_indode:  Cache sync failed ");
        return -1;
    }



    /**/
    uint32_t inode_table_block_num = fs->sb.inode_table_start + (inode_number-1)/(fs->sb.block_size/sizeof(*ino));
    
    uint32_t top_idx = (inode_table_block_num - fs->sb.inode_table_start)*(fs->sb.block_size/sizeof(*ino))+ 1;
    uint32_t bottom_idx = top_idx + fs->sb.block_size/sizeof(*ino) - 1;
    if (read_block(fs->fd, inode_table_block_num, ptr->cache) < 0){
        perror("inode_service: Cache hit failed :");
        return -1;
    }

    /* On succes update ptr idx*/
    ptr->block_num = inode_table_block_num;
    ptr->bottom_idx = bottom_idx;
    ptr->top_idx = top_idx;

    /* update the ino */

    offset = (size_t)(inode_number - ptr->top_idx);
    memcpy(ino, ptr->cache + offset * sizeof(*ino), sizeof(*ino));

    return 0;
};

int update_inode(struct newfs *fs, struct fs_inode *ino, uint32_t inode_number){

    size_t offset;
    struct inode_cache *ptr = fs->inode_cach;

    if (!fs || !ino || inode_number == 0)
        return -1;

    /* first time caching */
    if (!ptr->cache) {
        ptr->cache = malloc(fs->sb.block_size);
        if (!ptr->cache)
            return -1;
    }


    /* Check if inode is in cache */
    if ( ptr->top_idx != 0 && inode_number >= ptr->top_idx && inode_number <= ptr->bottom_idx){
        offset = (size_t)(inode_number - ptr->top_idx);
        memcpy(ptr->cache+offset*sizeof(*ino),ino,sizeof(*ino));
        return 0;
    }

    

    /* If not in cache flush the cache and request new cache */
     /* sync the cache with disk */
    if ( ptr->block_num !=0 && write_block(fs->fd, ptr->block_num, ptr->cache, fs->sb.block_size) <0 ){
        perror("get_indode:  Cache sync failed ");
        return -1;
    }



    /* create new cache */
    uint32_t inode_table_block_num = fs->sb.inode_table_start + (inode_number-1)/(fs->sb.block_size/sizeof(*ino));
    
    uint32_t top_idx = (inode_table_block_num - fs->sb.inode_table_start)*(fs->sb.block_size/sizeof(*ino))+ 1;
    uint32_t bottom_idx = top_idx + fs->sb.block_size/sizeof(*ino) - 1;
    if (read_block(fs->fd, inode_table_block_num, ptr->cache) < 0){
        perror("inode_service: Cache hit failed :");
        return -1;
    }

    /* On succes update ptr idx*/
    ptr->block_num = inode_table_block_num;
    ptr->bottom_idx = bottom_idx;
    ptr->top_idx = top_idx;

    /*update the inode in cache*/
    //cache should be flushed on exit 
    offset = (size_t)(inode_number - ptr->top_idx);
    memcpy(ptr->cache + offset * sizeof(*ino),ino, sizeof(*ino));


    return 0;
}

void flush_inode_cache(struct newfs *fs){

    struct inode_cache *ptr = fs->inode_cach;
    if ( ptr->block_num !=0 && write_block(fs->fd, ptr->block_num, ptr->cache, fs->sb.block_size) <0 ){
        perror("get_indode:  Cache sync failed ");
        return;
    }

}








