#include <newfs.h>
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>

/* Return 0 or 1 for the bit at position i (0..7) in *val_ptr.
   Bit numbering: 0 is MSB (bit 7). */
int readbit(uint8_t *val_ptr, int i) {
    uint8_t val = *val_ptr;
    uint8_t mask = (uint8_t)(1u << (7 - i));
    return (val & mask) ? 1 : 0;
}

void setbitN(uint8_t *val, int i) {
    uint8_t mask = (uint8_t)(1u << (7 - i));
    *val |= mask;
}

/* Scan BLOCK_SIZE bytes in bitmap_buf for a zero bit.
   Returns index of free bit (0..(BLOCK_SIZE*8-1)) and sets that bit.
   On failure returns -1 and sets errno = ENOMEM. */
int get_a_free_position(uint8_t *bitmap_buf) {
    if (!bitmap_buf) {
        errno = EINVAL;
        return -1;
    }

    for (int byte = 0; byte < BLOCK_SIZE; ++byte) {
        uint8_t *val = bitmap_buf + byte;
        for (int bit = 0; bit < 8; ++bit) {
            if (readbit(val, bit) == 0) {
                setbitN(val, bit);
                return byte * 8 + bit;
            }
        }
    }

    errno = ENOMEM;
    return -1;
}

int main(int argc, char **argv) {
    int fd = -1;
    int inode = -1;
    int block = -1;
    struct fs_inode ino;
    struct fs_dirent dir;
    uint8_t *inode_bitmap = NULL;
    uint8_t *block_bitmap = NULL;
    uint8_t *inode_table = NULL;
    uint8_t *rootfs = NULL;

    if (argc < 3) {
        fprintf(stderr, "Usage: %s img filename\n", argv[0]);
        return 1;
    }

    /* check filename: no spaces, not empty, fits into dir.name */
    const char *name = argv[2];
    if (name[0] == '\0') {
        fprintf(stderr, "error: filename cannot be empty\n");
        return 1;
    }
    for (const char *p = name; *p; ++p) {
        if (*p == ' ') {
            fprintf(stderr, "error: white spaces are not allowed in filenames\n");
            return 1;
        }
    }

    /* filename length limit: assume dir.name size is 28 (indexes 0..26 plus terminator at 27)
       If your fs uses a different length, adjust NAME_MAX accordingly. */
    enum { NAME_MAX = 27 }; /* allow up to 27 chars, reserve one for '\0' at [27] */
    size_t name_len = strnlen(name, NAME_MAX + 1);
    if (name_len > NAME_MAX) {
        fprintf(stderr, "error: filename too long (max %d characters)\n", NAME_MAX);
        return 1;
    }

    fd = open(argv[1], O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    inode_bitmap = malloc(BLOCK_SIZE);
    if (!inode_bitmap) {
        perror("malloc inode_bitmap");
        goto cleanup;
    }

    inode_table = malloc(BLOCK_SIZE);
    if (!inode_table) {
        perror("malloc inode_table");
        goto cleanup;
    }

    rootfs = malloc(BLOCK_SIZE);
    if (!rootfs) {
        perror("malloc rootfs");
        goto cleanup;
    }

    block_bitmap = malloc(BLOCK_SIZE);
    if (!block_bitmap) {                 /* fixed: check block_bitmap, not inode_table */
        perror("malloc block_bitmap");
        goto cleanup;
    }

    memset(inode_bitmap, 0, BLOCK_SIZE);
    memset(inode_table, 0, BLOCK_SIZE);
    memset(rootfs, 0, BLOCK_SIZE);
    memset(block_bitmap, 0, BLOCK_SIZE);

    /* Read required blocks from image */
    if (read_block(fd, INODE_BITMAP_START, inode_bitmap) != 0) {
        perror("reading inode_bitmap block");
        goto cleanup;
    }
    if (read_block(fd, INODE_TABLE_START, inode_table) != 0) {
        perror("reading inode_table block");
        goto cleanup;
    }
    if (read_block(fd, BLOCK_BITMAP_START, block_bitmap) != 0) {
        perror("reading block_bitmap block");
        goto cleanup;
    }
    if (read_block(fd, DATA_BLOCK_START, rootfs) != 0) {
        perror("reading rootfs block");
        goto cleanup;
    }

    inode = get_a_free_position(inode_bitmap);
    if (inode < 0) {
        perror("get free inode");
        goto cleanup;
    }

    block = get_a_free_position(block_bitmap);
    if (block < 0) {
        perror("get free block");
        goto cleanup;
    }

    /* Populate inode structure */
    uint32_t now = (uint32_t)time(NULL);
    memset(&ino, 0, sizeof(ino));
    ino.mode  = 0x755;
    ino.uid   = 0;
    ino.size  = 0;
    ino.links = 2;
    ino.atime = now;
    ino.mtime = now;
    ino.ctime = now;
    for (int i = 0; i < DIRECT_PTRS; ++i) ino.direct[i] = 0;
    ino.direct[0] = block;

    /* populate dirent structure */
    memset(&dir, 0, sizeof(dir));
    /* ensure dir.name has room for NAME_MAX chars and null terminator at index NAME_MAX */
    memset(dir.name, 0, sizeof(dir.name));
    /* copy up to NAME_MAX characters and ensure null termination at final position */
    memcpy(dir.name, name, name_len);
    dir.name[NAME_MAX] = '\0'; /* safe-guard null termination */
    dir.inode = inode;

    /* Write inode into inode_table buffer at correct offset.
       Check that inode fits into the single-block inode table (if your inode table spans multiple blocks,
       you must read/write multiple blocks accordingly). */
    size_t ino_offset = (size_t)inode * sizeof(struct fs_inode);
    if (ino_offset + sizeof(struct fs_inode) > (size_t)BLOCK_SIZE) {
        fprintf(stderr, "inode index %d out of range for single-block inode table\n", inode);
        errno = E2BIG;
        goto cleanup;
    }
    memcpy(inode_table + ino_offset, &ino, sizeof(struct fs_inode));

    /* Find a free dirent slot in rootfs (data block) */
    int dir_offset = -1;
    for (int off = 0; off + (int)sizeof(struct fs_dirent) <= BLOCK_SIZE; off += sizeof(struct fs_dirent)) {
        struct fs_dirent *ptr = (struct fs_dirent *)(rootfs + off);
        if (ptr->inode == 0) {
            dir_offset = off;
            break;
        }
    }
    if (dir_offset < 0) {
        fprintf(stderr, "no free directory entry in rootfs block\n");
        errno = ENOSPC;
        goto cleanup;
    }
    memcpy(rootfs + dir_offset, &dir, sizeof(struct fs_dirent));

    /* Write buffers back to disk image.
       The write_block signature used here matches the original code: write_block(fd, blocknum, buf, BLOCK_SIZE).
       If your write_block only takes three args, change accordingly. */
    if (write_block(fd, INODE_BITMAP_START, inode_bitmap, BLOCK_SIZE) != 0) {
        perror("writing inode_bitmap block");
        goto cleanup;
    }
    if (write_block(fd, INODE_TABLE_START, inode_table, BLOCK_SIZE) != 0) {
        perror("writing inode_table block");
        goto cleanup;
    }
    if (write_block(fd, BLOCK_BITMAP_START, block_bitmap, BLOCK_SIZE) != 0) {
        perror("writing block_bitmap block");
        goto cleanup;
    }
    if (write_block(fd, DATA_BLOCK_START, rootfs, BLOCK_SIZE) != 0) {
        perror("writing rootfs block");
        goto cleanup;
    }

cleanup:
    if (inode_bitmap) free(inode_bitmap);
    if (inode_table) free(inode_table);
    if (rootfs) free(rootfs);
    if (block_bitmap) free(block_bitmap);
    if (fd >= 0) close(fd);
    return 0;
}
