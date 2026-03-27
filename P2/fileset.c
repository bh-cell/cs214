#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "fileset.h"

#define INITIAL_CAPACITY 4


void fileset_init(FileSet *fs) {
    fs->capacity = INITIAL_CAPACITY;
    fs->size = 0;
    fs->files = malloc(fs->capacity * sizeof(char *));

    if (fs->files == NULL) {
        fprintf(stderr, "memory allocation failed\n");
        exit(EXIT_FAILURE);
    
    }

}

static void fileset_grow(FileSet *fs) {
    fs->capacity *= 2;
    fs->files = realloc(fs->files, fs->capacity * sizeof(char *));

    if (fs->files == NULL) {
        fprintf(stderr, "memory reallocation failed\n");
        exit(EXIT_FAILURE);
    }
}


void fileset_add(FileSet *fs, char *path) {
    if (fs->size == fs->capacity) fileset_grow(fs);

    char *new_path = malloc(strlen(path) + 1);

    if (new_path == NULL) {
        fprintf(stderr, "memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    strcpy(new_path, path);
    fs->files[fs->size] = new_path;
    fs->size++;


}

void fileset_free(FileSet *fs) {

    for (int i = 0; i < fs->size; i++) {
        free(fs->files[i]);
    }

    free(fs->files);
    fs->files = NULL;
    fs->size = 0;
    fs->capacity = 0;

}

