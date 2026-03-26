#ifndef _HASHTABLE_H
#define _HASHTABLE_H

typedef struct HashNode {
    int count;
    char* word;
    struct HashNode* next;
} HashNode;

void add(char *word);
void retrieve_count(char *word);
void free_table();

#endif