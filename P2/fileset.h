#ifndef FILESET_H
#define FILESET_H


typedef struct {
    char **files;
    int size;
    int capacity;
} FileSet;

void fileset_init(FileSet *fs);
void fileset_add(FileSet *fs, char *path);
void fileset_free(FileSet *fs);

#endif

