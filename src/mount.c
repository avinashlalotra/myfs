#include "newfs.h"
#include "hlist.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <inode_service.h>
#include <ops.h>

static struct newfs *fs = NULL;

static uint8_t * rootfs_buffer = NULL;
static uint8_t * inode_buffer = NULL;
static uint8_t * superblock_buffer = NULL;
static uint8_t * inode_bitmap_buffer = NULL;
static uint8_t * block_bitmap_buffer = NULL;

static int FS_fd = 0;




void __ls_dirs(struct hlist *rootfs){

    int files = 0;
    struct fs_dirent* dir;
    struct hlist *current = rootfs;

    if (current == NULL){
        fprintf(stderr, "[Log] mount/__ls_dirs rootfs is NULL. Nothing to print\n");
        return;
    }
    
    printf("\n");
    
    while(current != NULL){
        
        dir = (struct fs_dirent *)current->node;
        for(int i=0;i<28;i++){
            if(dir->name[i] == '\0') {break;}
            printf("%c", dir->name[i]);
        }
        printf(" ");

        current = current->next;
        files++;
    };

    printf("\n                 ");
    printf(" %d files \n",files);
}

/* Initialize the global file descriptor . Programe terminates on Failure */
void __init_FS(const char * filename){

    FS_fd = open(filename, O_RDWR);
    fs = (struct newfs *) malloc (sizeof(*fs));

    if (FS_fd < 0 || !fs ){
        perror("mount: __init_FS() ");
        exit(1);
    }
    fs->fd = FS_fd;


    printf("File system Initilization Started....................\n");
    printf("---------------------------fd : %d-----------------------\n",FS_fd);
}


void __init__superblocks(void){

    struct fs_superblock *sb;
    sb = &fs->sb;

    superblock_buffer = (uint8_t*) malloc(BLOCK_SIZE);

    if (!superblock_buffer || !sb){
        perror("mount : init_superblocks ");
        return;
    }
    // we have a superblock at 0
    // TODO mutex
    if (read_block(FS_fd, 0, superblock_buffer) != 0){
        perror("mount : __init_superblocks ");
        return;
    }

    memcpy(sb,superblock_buffer,sizeof(*sb));
   

    printf("Initiliazed superblocks.....................\n");
    printf("Magic: 0x%x\n", sb->magic);
    printf("Version: %u\n", sb->version);
    printf("Block size: %u\n", sb->block_size);
    printf("Total blocks: %u\n", sb->block_count);
    printf("Total inodes: %u\n", sb->inode_count);
    printf("Inode bitmap start: %u\n", sb->inode_bitmap_start);
    printf("Block bitmap start: %u\n", sb->block_bitmap_start);
    printf("Inode table start: %u\n", sb->inode_table_start);
    printf("Data block start: %u\n", sb->data_block_start);
    printf("Root inode: %u\n", sb->root_inode);
    printf("FS state: %u\n", sb->fs_state);

}

void __init__rootfs(void){


    struct fs_dirent *dir;
    rootfs_buffer = (uint8_t *) malloc(BLOCK_SIZE);
    if (!rootfs_buffer)
        return;

    // we have a dirent in #DATA_BLOCK_START at 0
    // TODO mutex
    if (read_block(FS_fd, DATA_BLOCK_START, rootfs_buffer) != 0){
        perror("mount : __dirs() ");
        return;
    }

    for(int i=0; i + sizeof(*dir) <= BLOCK_SIZE; i += sizeof(*dir)){

        dir = (struct fs_dirent *)(rootfs_buffer+i);
        if (dir->inode == 0)
            break;
        
        if (insert(&fs->rootfs, dir,sizeof(*dir)) < 0){
            fprintf(stderr, "mount __init_rootfs : insertion failed\n");
        }
    }

    // printf("Initiliazed dirs.........................\n");
    __ls_dirs(fs->rootfs);
}

void __init__inode_tables(void){

    struct inode_cache * cache = (struct inode_cache*)malloc(sizeof(*cache));
    if (!cache)
        return;
    memset(cache, 0, sizeof(*cache));
    fs->inode_cach = cache;


    inode_buffer = (uint8_t *) malloc (BLOCK_SIZE);
    if (!inode_buffer)
        return;

    for (int i=INODE_TABLE_START; i < INODE_TABLE_START+NO_OF_INODE_TABLE_BLOCKS; i++){
        if (read_block(FS_fd,i,inode_buffer) != 0){
            perror("mount : __dirs() ");
            return;
        
        if (insert(&fs->inode_table, inode_buffer,BLOCK_SIZE) < 0){
            fprintf(stderr, "mount __init_inode_tables : insertion failed\n");
        }
        }
    }
    // printf("mount : Initilized inode tables \n");

}
void __init__inode_bitmaps(void){

    inode_bitmap_buffer = (uint8_t *) malloc (BLOCK_SIZE);
    if (!inode_bitmap_buffer)
        return;
    
    for (int i=INODE_BITMAP_START; i <= INODE_BITMAP_END; i++){
        if (read_block(FS_fd,i,inode_bitmap_buffer) != 0){
            perror("mount : __dirs() ");
            return;
        
        if (insert(&fs->inode_bitmap, inode_bitmap_buffer,BLOCK_SIZE) < 0){
            fprintf(stderr, "mount __init_inode_bitmap : insertion failed\n");
        }
        }
    }
    

}
void __init__block_bitmaps(void){

    block_bitmap_buffer = (uint8_t *) malloc (BLOCK_SIZE);
    if (!block_bitmap_buffer)
        return;
    
    for (int i=BLOCK_BITMAP_START; i <= BLOCK_BITMAP_END; i++){
        if (read_block(FS_fd,i,block_bitmap_buffer) != 0){
            perror("mount : __dirs() ");
            return;
        
        if (insert(&fs->block_bitmap, block_bitmap_buffer,BLOCK_SIZE) < 0){
            fprintf(stderr, "mount __init_inode_bitmap : insertion failed\n");
        }
        }
    }
    
}


void __on_exit(void){


    flush_inode_cache(fs);
    free_hlist(fs->rootfs);
    free_hlist(fs->inode_table);
    free_hlist(fs->inode_bitmap);
    free_hlist(fs->block_bitmap);
    free(rootfs_buffer);
    free(superblock_buffer);
    free(block_bitmap_buffer);
    free(inode_bitmap_buffer);
    free(inode_buffer);
    free(fs->inode_cach->cache);
    free(fs->inode_cach);
    close(fs->fd);
    free(fs);

}



int main( int argc, char **argv){

    if (argc < 2){
        printf("Usage : %s filename \n \
            %s ex. filename sd.img ", argv[0], argv[0]);
        return 0;
    }
    atexit(__on_exit);
    __init_FS(argv[1]);
    

    __init__superblocks();
    __init__rootfs();
    __init__block_bitmaps();
    __init__inode_bitmaps();
    __init__inode_tables();


if (argc > 2) {

    if (!strcmp("-ls", argv[2])) {

        if (argc >= 4) {
            ls(fs, argv[3]);
        } else {
            printf("Usage: %s <img> -ls <filename>\n", argv[0]);
        }

    } else if (!strcmp("-cat", argv[2])) {

        if (argc >= 4) {
            cat(fs, argv[3]);
        } else {
            printf("Usage: %s <img> -cat <filename>\n", argv[0]);
        }

    } else if (!strcmp("-echo", argv[2])) {

        if (argc >= 5) {
            echo(fs, argv[3], argv[4]);
        } else {
            printf("Usage: %s <img> -echo <filename> <content>\n", argv[0]);
        }

    } else {
        printf("Usage:\n");
        printf("  %s <img> -ls <filename>\n",  argv[0]);
        printf("  %s <img> -cat <filename>\n", argv[0]);
        printf("  %s <img> -echo <filename> <content>\n", argv[0]);
    }
}


    return 0;
}







