#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "mymalloc.h"

#define MEMLENGTH 4096
static union {
    char bytes[MEMLENGTH];
    double not_used;
} heap;

const INIT;

typedef struct {
    int size;
    int allocated; // 1 allocated, 0 free 
} header_t;

void* mymalloc (size_t size, char *file, int line) {

}

void myfree (void *ptr, char *file, int line) {
    if(ptr == NULL) {
        printf("free: Inappropriate pointer (%s:%d)", file, line);
        return;
    }

    char *curr = heap.bytes;
    header_t *block = NULL;

    while(curr != NULL) {
        header_t *temp = (header_t *) curr;

        if(curr == ptr) {
            block = ptr;
            break;
        }

        curr += temp->size + sizeof(header_t);
    }

    if(block == NULL || block->allocated == 0) {
        printf("free: Inappropriate pointer (%s:%d)", file, line);
        return;
    }
    
    block->allocated = 0;
}