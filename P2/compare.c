#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "hashTable.h"

#define DEFAULT_SIZE 10

int main (int argc, char **argv) {
    int file_count = 5; // number of files (to be implemented);
    HashNode*** tables = calloc(file_count, sizeof(HashNode**));

    for (int i = 0; i < file_count; i++) {
        tables[i] = calloc(DEFAULT_SIZE, sizeof(HashNode*));
    }
}