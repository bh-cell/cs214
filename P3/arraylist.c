#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "arraylist.h"

#define INITIAL_CAPACITY 4


void al_init(ArrayList *al) {
    al->capacity = INITIAL_CAPACITY;
    al->size = 0;
    al->strings = malloc(al->capacity * sizeof(char *));

    if (al->strings == NULL) {
        fprintf(stderr, "memory allocation failed\n");
        exit(EXIT_FAILURE);
    
    }

}

static void al_grow(ArrayList *al) {
    al->capacity *= 2;
    al->strings = realloc(al->strings, al->capacity * sizeof(char *));

    if (al->strings == NULL) {
        fprintf(stderr, "memory reallocation failed\n");
        exit(EXIT_FAILURE);
    }

}


void al_add(ArrayList *al, char *str) {
    if (al->size == al->capacity) al_grow(al);

    char *new_str = malloc(strlen(str) + 1);

    if (new_str == NULL) {
        fprintf(stderr, "memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    strcpy(new_str, str);
    al->strings[al->size] = new_str;
    al->size++;

}

char **stringlist_to_array(ArrayList *al) {

    char **final_array = malloc(sizeof(char*) * (al->size + 1));

    if (final_array == NULL) {
        fprintf(stderr, "memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    memcpy(final_array, al->strings, al->size * sizeof(char *));
    final_array[al->size] = NULL;
    return final_array;

}

void al_free(ArrayList *al) {

    for (int i = 0; i < al->size; i++) {
        free(al->strings[i]);
    }

    free(al->strings);
    al->strings = NULL;
    al->size = 0;
    al->capacity = 0;

}

void al_free_shallow(ArrayList *al) {
    free(al->strings);
    al->strings = NULL;
    al->size = 0;
    al->capacity = 0;
}

