#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "mymalloc.h"

#define MEMLENGTH 4096
static union {
    char bytes[MEMLENGTH];
    double not_used;
} heap;

static int INIT = 0; // 1 initialized, 0 not initialized

typedef struct {
    int size;
    int allocated; // 1 allocated, 0 free 
} header_t;

void leak_detector(void);

void initialize() {

    header_t *ptr = (header_t*) heap.bytes;
    ptr->size = MEMLENGTH;
    ptr->allocated = 0;
    INIT = 1;
    atexit(leak_detector);

}

void leak_detector(){
    header_t *current = (header_t*) heap.bytes;
    int leaked_objects = 0;
    int leaked_bytes = 0;

    while ((char*) current < heap.bytes + MEMLENGTH) {
        if (current->allocated == 1) {
            leaked_objects++;
            leaked_bytes += (current->size - sizeof(header_t));
        }

        current = (header_t*) ((char*)current + current->size);
    }

    if (leaked_objects) {
        printf("mymalloc: %d bytes leaked in %d objects.\n", leaked_bytes, leaked_objects);
        return;
    }
    
}


void* mymalloc (size_t size, char *file, int line) {
    if (size == 0) {
        fprintf(stderr, "malloc: Unable to allocate %d bytes (%s:%d)\n", (int) size, file, line);
        return NULL;
    } 

    if (INIT == 0) initialize();
    
    size_t aligned_size = (size + 7) & ~7;
    size_t alignment = sizeof(double);
    header_t *current = (header_t*) heap.bytes;
    size_t requested_size = sizeof(header_t) + aligned_size;

    while ((char*)current < heap.bytes + MEMLENGTH) {
        if (current->allocated == 0 && current->size >= requested_size) {
            size_t remainder = current->size - requested_size;
            size_t enough_space = sizeof(header_t) + alignment;

            // in the case that there is enough space to split a chuck into two separate chunks
            if (remainder >= enough_space) {
                current->size = requested_size;
                current->allocated = 1;
                header_t *new_header = (header_t*)((char*)current + requested_size);
                new_header->size = remainder;
                new_header->allocated = 0;
            } else {
                current->allocated = 1;
            }

            char *payload = (char*)current + sizeof(header_t); // ptr to payload of chunk; offset by metadata size
            return payload;
        }

        current = (header_t*) ((char*)current + current->size); // next chunk
    }

    fprintf(stderr, "malloc: Unable to allocate %d bytes (%s:%d)\n", (int) size, file, line);
    return NULL;
}

void myfree (void *ptr, char *file, int line) {
    if (INIT == 0) initialize();

    if(ptr == NULL) {
        printf("free: Inappropriate pointer (%s:%d)\n", file, line);
        return exit(2);
    }

    header_t *current = (header_t *) heap.bytes;
    int match = 0; // 1 if a heap pointer matches with the pointer parameter, 0 if no match

    while((char*)current < heap.bytes + MEMLENGTH) {
        char *payload = (char*)current + sizeof(header_t);

        if(payload == ptr) { // check if the payload pointer and the parameter pointer are the same
            match = 1;
            break;
        }

        current = (header_t*) ((char*)current + current->size); // next chunk
    }

    if(match == 0 || current->allocated == 0) {
        printf("free: Inappropriate pointer (%s:%d)\n", file, line);
        return exit(2);
    }
    
    current->allocated = 0;

    // check for chunks to coalesce throughout the heap
    current = (header_t *) heap.bytes;
    while((char *) current < heap.bytes + MEMLENGTH) {
        header_t *next = (header_t*) ((char*)current + current->size);

        if((char *) next >= heap.bytes + MEMLENGTH) break;
        
        if(current->allocated == 0 && next->allocated == 0) current->size += next->size;
        else current = next;
    }
}