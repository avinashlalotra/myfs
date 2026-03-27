#include "newfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>


struct fs_dirent_list {
    struct fs_dirent dir;
    struct fs_dirent_list *next;
}; 

struct fs_dirent_list *head_of_dirent(uint8_t* dirent_buf) {

    struct fs_dirent *ptr_head = (struct fs_dirent *)dirent_buf;

    if (ptr_head->inode == 0)
        return NULL;

    struct fs_dirent_list *hlist =
        malloc(sizeof(struct fs_dirent_list));

    hlist->dir.inode = ptr_head->inode;
    strncpy(hlist->dir.name, ptr_head->name,sizeof(ptr_head->name));
    hlist->next = NULL;

    struct fs_dirent_list *current = hlist;

    for (int i = sizeof(struct fs_dirent);
         i + sizeof(struct fs_dirent) <= BLOCK_SIZE;
         i += sizeof(struct fs_dirent)) {

        struct fs_dirent *ptr_inode =
            (struct fs_dirent *)(dirent_buf + i);

        if (ptr_inode->inode == 0)
            break;

        struct fs_dirent_list *node =
            malloc(sizeof(struct fs_dirent_list));

       node->dir.inode = ptr_inode->inode;
       strncpy(node->dir.name, ptr_inode->name,sizeof(ptr_inode->name));
       node->next = NULL; 

        current->next = node;
        current = node;
    }



    struct fs_dirent_list *sexynodes[2];
    
    sexynodes[0]= (struct fs_dirent_list *) malloc(2 * sizeof(struct fs_dirent_list));
    sexynodes[1]= (struct fs_dirent_list *) malloc(2 * sizeof(struct fs_dirent_list));
    
    sexynodes[0]->dir.inode = 2;
    sexynodes[1]->dir.inode = 2;

    strncpy(sexynodes[0]->dir.name, "HelloWorld",sizeof(sexynodes[0]->dir.name) - 1);
    strncpy(sexynodes[1]->dir.name,"Hellowrold2",sizeof(sexynodes[1]->dir.name) - 1);

    sexynodes[0]->next = sexynodes[1];
    sexynodes[1]->next = NULL;

    current->next = sexynodes[0];
    

    return hlist;
}



void free_hlist(struct fs_dirent_list *hlist){

    struct fs_dirent_list *current = hlist;
    struct fs_dirent_list *next = hlist;


    while (next != NULL){
        next = current->next;
        free(current);
        current = next;
    }
}


void print_dirent_list(struct fs_dirent_list *hlist){

    struct fs_dirent_list *current = hlist;
    printf("\n");

    while (current != NULL) {
        for (int i=0; i<28; i++){
            if (current->dir.name[i]=='\0'){break;}
            printf("%c",current->dir.name[i]);
        };
        printf(" ");

        current = current->next;

    }

    printf("\n");


}


int main(int argc, char **argv){

    if (argc < 2){
        fprintf(stderr, "Usage: %s img", argv[0]);
        return 1;
    }


    int fd = open(argv[1], O_RDONLY);

    if (fd < 0) {
        perror("ls: ");
        return 1;
    }

    uint8_t *data_buf = (uint8_t *) malloc(BLOCK_SIZE);
    memset(data_buf,0,BLOCK_SIZE);

    /* Lets read the root dir data block */
    if ( read_block(fd, DATA_BLOCK_START, data_buf) != 0 ){
        perror("ls: reading data block ");
        free(data_buf);
        return 1;
    }

    /**/

    struct fs_dirent_list *hlist = head_of_dirent(data_buf);
    print_dirent_list(hlist);

    free_hlist(hlist);
    free(data_buf);
    return 0;
}


