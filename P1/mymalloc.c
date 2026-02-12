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

}