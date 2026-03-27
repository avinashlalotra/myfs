#include "hlist.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int insert(struct hlist ** head,void *node, int size){

    void *buf;
    
    if ( !head || !node)
        return -1;

    
    buf = (void *) malloc(size);

    
    memcpy(buf, node, size);
    struct hlist *current;
    struct hlist *ptr = (struct hlist *)malloc(sizeof(*ptr));
    
    if (!ptr){
        free(buf);
        return -1;
    }


    ptr->node = buf;
    ptr->next = NULL;


    if ( *head == NULL ) {
        *head = ptr;
        return 0;
    }

    current = *head;
    while(current->next !=NULL){
        current = current->next;
    }

    current->next = ptr;
    return 0;
    
    
}

int free_hlist(struct hlist * head){

    struct hlist *next;
    struct hlist *current = head;

    while(current != NULL){

        next = current->next;
        free(current->node);
        free(current);
        current=next;
    }

    return 0;
}


