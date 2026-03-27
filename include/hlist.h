#include <stdlib.h>
#include <stdio.h>


struct hlist {
    void * node;
    struct hlist *next;
};

/**
 *  Copies the node buf into the hlist 
 *  caller should free the node buf after use
 */
int insert(struct hlist ** head,void *node_buf, int size);

int free_hlist(struct hlist * head);

