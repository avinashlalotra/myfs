#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include "newfs.h"

#define BLOCK_SIZE 4096

int main(int argc, char **argv) {

    int num=0;
    struct fs_superblock sb;
    uint8_t *buf;

    if (argc != 2) {
        printf("usage: %s <disk.img>\n", argv[0]);
        return 1;
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    

    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        perror("read");
        return 1;
    }

    printf("Magic: 0x%x\n", sb.magic);
    printf("Version: %u\n", sb.version);
    printf("Block size: %u\n", sb.block_size);
    printf("Total blocks: %u\n", sb.block_count);
    printf("Total inodes: %u\n", sb.inode_count);
    printf("Inode bitmap start: %u\n", sb.inode_bitmap_start);
    printf("Block bitmap start: %u\n", sb.block_bitmap_start);
    printf("Inode table start: %u\n", sb.inode_table_start);
    printf("Data block start: %u\n", sb.data_block_start);
    printf("Root inode: %u\n", sb.root_inode);
    printf("FS state: %u\n", sb.fs_state);

    if (sb.magic != MAGIC){
        fprintf(stderr, "Raw disk : Please format it with mkfs first \n");
        close(fd);
        return 1;
    }


    printf("Enter the number of Blocks to read: ");
    if (scanf("%d", &num) != 1) {
        fprintf(stderr, "Error: expected an integer.\n");
        exit(1);
}


    printf("Reading the Blocks\n");
    /* create output directory (uses system to avoid adding headers) */
    system("mkdir -p blocks");

    /* allocate buffer for one block */
    buf = malloc(BLOCK_SIZE);
    if (!buf) {
        fprintf(stderr, "unable to allocate block buffer\n");
        close(fd);
        return 1;
    }

    /* read user specified blocks and write each to blocks/blockNNN */
    
        if (read_block(fd, num, buf) != 0) {
            fprintf(stderr, "read_block failed for block %u\n", num);
            /* continue so we still attempt remaining blocks */
        }
        printf("Read %d block from image\n",num);
        char path[256];
        snprintf(path, sizeof(path), "blocks/block%05u", num);
        int out = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (out < 0) {
            perror("open output");
            goto clean;

        }
        ssize_t written = write(out, buf, BLOCK_SIZE);
        if (written != BLOCK_SIZE) {
            fprintf(stderr, "short write for %s: %zd\n", path, written);
            close(out);
            goto clean;
        }
        printf("Wrote %d block from image to blocks/block%i\n",num,num);
        close(out);
    
clean:
    free(buf);    
    close(fd);
    return 0;
}
