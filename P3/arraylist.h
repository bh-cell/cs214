#ifndef ARRAYLIST_H
#define ARRAYLIST_H_


typedef struct {
    char **strings;
    int size;
    int capacity;
} ArrayList;

void al_init(ArrayList *al);
void al_add(ArrayList *al, char *str);
char **stringlist_to_array(ArrayList *al);
void al_free(ArrayList *al);
void al_free_shallow(ArrayList *al);

#endif
