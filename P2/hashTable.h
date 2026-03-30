#ifndef HASHTABLE_H
#define HASHTABLE_H

typedef struct HashNode {
    char *word;
    int count;
    struct HashNode *next;
} HashNode;

typedef struct {
    HashNode **buckets;
    int size;      // number of buckets
    int count;     // number of HashNode elements
    int total_word_count;  // number of words
} HashTable;

void ht_init(HashTable *ht);
void ht_add_word(HashTable *ht, char *word);
int ht_get_count(HashTable *ht, char *word);
void ht_free(HashTable *ht);

#endif