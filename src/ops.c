#include <newfs.h>
#include <ops.h>
#include <hlist.h>
#include <string.h>
#include <errno.h>
#include <inode_service.h>
#include <stdio.h>
#include <time.h>



static void mode_to_ls(uint16_t mode, char out[11])
{
    out[0] = (mode & 040000) ? 'd' : '-';

    out[1] = (mode & 00400) ? 'r' : '-';
    out[2] = (mode & 00200) ? 'w' : '-';
    out[3] = (mode & 00100) ? 'x' : '-';

    out[4] = (mode & 00040) ? 'r' : '-';
    out[5] = (mode & 00020) ? 'w' : '-';
    out[6] = (mode & 00010) ? 'x' : '-';

    out[7] = (mode & 00004) ? 'r' : '-';
    out[8] = (mode & 00002) ? 'w' : '-';
    out[9] = (mode & 00001) ? 'x' : '-';

    out[10] = '\0';
}

static void fmt_size(uint32_t size, char *buf)
{
    if (size < 1024) {
        sprintf(buf, "%uK", size);
    } else if (size < 1024*1024) {
        sprintf(buf, "%uK", size / 1024);
    } else {
        sprintf(buf, "%uM", size / (1024*1024));
    }
}

void print_ls_line(const struct fs_inode *ino,
                   const char *name)
{
    char perm[11];
    char sizebuf[16];
    char timebuf[32];

    mode_to_ls(ino->mode, perm);
    fmt_size(ino->size, sizebuf);

    time_t t = ino->mtime;
    struct tm *tm = localtime(&t);

    strftime(timebuf, sizeof(timebuf), "%b %d %H:%M", tm);

    printf("%s %u %d %d %s %s %s\n",
           perm,
           ino->links,
           ino->uid,
           ino->gid,
           sizebuf,
           timebuf,
           name);
};

int search(struct hlist *rootfs, char *filename, struct fs_dirent *fs_file ){

    struct hlist *curr = rootfs;
    struct fs_dirent *file;


    while ( curr != NULL){
        file = (struct fs_dirent *)curr->node;
       
        if (!strcmp(file->name,filename)){
            memcpy(fs_file, file,sizeof(*fs_file));
            return 0;
        }
        curr = curr->next;
    }
    return -1;
}

int ls(struct newfs *fs, char *filename){

    struct fs_dirent file;
    struct fs_inode ino;

    if (search(fs->rootfs, filename, &file) < 0) {
        errno = ENOENT;
        perror(filename);
        return -1;
    }

    if ( get_inode(fs,file.inode, &ino) < 0){
        fprintf(stderr,"ls: Inode fetching failed\n");
        return -1;
    }

    print_ls_line(&ino, file.name);

    return 0;

}

int cat (struct newfs *fs, char *filename){

    int blocks;
    uint8_t remaining;
    uint8_t buf[BLOCK_SIZE];

    struct fs_dirent file;
    struct fs_inode ino;

    if (search(fs->rootfs, filename, &file) < 0) {
        errno = ENOENT;
        perror(filename);
        return -1;
    }
    if (get_inode(fs,file.inode, &ino) < 0){
        fprintf(stderr,"ls: Inode fetching failed\n");
        return -1;
    }

    printf("Contents of %s: ",filename);
    if (ino.size == 0){
         printf("(empty) \n");
         return 0;
    }
    printf("\n");

    remaining = ino.size;
    blocks = (ino.size + fs->sb.block_size - 1) / fs->sb.block_size;

    for (int i = 0; i < blocks; i++) {

        if (read_block(fs->fd, ino.direct[i], buf) < 0) {
            perror("cat: read_block");
            return -1;
        }

        int to_print = remaining < fs->sb.block_size ? remaining : fs->sb.block_size;

        for (int r = 0; r < to_print; r++)
            putchar(buf[r]);

        remaining -= to_print;
    }
    printf("\n");

    return 0;

}

int echo (struct newfs *fs, char *filename ,char *content){

    int size=0;

    struct fs_dirent file;
    struct fs_inode ino;

    if (search(fs->rootfs, filename, &file) < 0) {
        errno = ENOENT;
        perror(filename);
        return -1;
    }
    if (get_inode(fs,file.inode, &ino) < 0){
        fprintf(stderr,"ls: Inode fetching failed\n");
        return -1;
    }

    /**
     * calculate size of bytestream 
     * it will be terminated by \0 */
    
    char *ptr = content;
    while(*ptr != '\0'){
        ptr++;
        size++;
    }

    if ((uint32_t)size > 12*fs->sb.block_size){
         printf("echo: Max file size reached.\n");
         return 0;
    }

    int block_size = fs->sb.block_size;
    int blocks = (size + block_size - 1) / block_size;

    int written = 0;

    for (int i = 0; i < blocks; i++) {

        uint8_t buf[BLOCK_SIZE];

        /* compute how many bytes go into this block */
        int to_write = size - written;
        if (to_write > block_size)
            to_write = block_size;

        /* copy the correct slice */
        memcpy(buf, content + written, to_write);

        /* partial block write (your version) */
        if (write_block(fs->fd, ino.direct[i], buf, to_write) < 0) {
            perror("echo: write_block");
            return -1;
        }

        written += to_write;
    }

    ino.size = size;
    if (update_inode(fs,&ino,file.inode) < 0) {
        fprintf(stderr, "echo: inode update failed\n");
        return -1;
    }
    return  0;

}




