#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "hashTable.h"

#define INITIAL_SIZE 4
#define LOAD_FACTOR 0.75

int hash(char* str, int size) {
    unsigned long long hash = 0;
	int len = (int) strlen(str);
    for (int i = 0; i < len; i++)
        hash += str[i] * pow(31, len - (i + 1));
    return hash % size;
}

void ht_init(HashTable *ht) {
    ht->size = INITIAL_SIZE;
    ht->count = 0;
	ht->total_word_count = 0;
    ht->buckets = calloc(ht->size, sizeof(HashNode *));

	if(ht->buckets == NULL) {
		fprintf(stderr, "memory reallocation failed\n");
        exit(EXIT_FAILURE);
	}
}

void ht_resize(HashTable *ht) {
	int old_table_size = ht->size;
	HashNode **old_buckets = ht->buckets;

	ht->size *= 2;
	ht->buckets = calloc(ht->size, sizeof(HashNode *));

	if(ht->buckets == NULL) {
		fprintf(stderr, "memory reallocation failed\n");
        exit(EXIT_FAILURE);
	}

	for(int i = 0; i < old_table_size; i++) {
		HashNode* current = old_buckets[i];
		while(current != NULL) {
			HashNode* next = current->next;

			int key = hash(current->word, ht->size);
			current->next = ht->buckets[key];
            ht->buckets[key] = current;

            current = next;
		}
	}

	free(old_buckets);
}

void ht_add_word(HashTable *ht, char* word) {
	ht->total_word_count++;

	int key = hash(word, ht->size);
	HashNode *current = ht->buckets[key];

	while(current != NULL) {
		if(strcmp(current->word, word) == 0) {
			current->count++;
			return;
		}

		current = current->next;
	}

	HashNode *new_node = malloc(sizeof(HashNode));

	if(new_node == NULL) {
		fprintf(stderr, "memory reallocation failed\n");
        exit(EXIT_FAILURE);
	}

	new_node->word = malloc(strlen(word) + 1);

	if(new_node->word == NULL) {
		fprintf(stderr, "memory reallocation failed\n");
        exit(EXIT_FAILURE);
	}

	strcpy(new_node->word, word);
	new_node->count = 1;
	new_node->next = ht->buckets[key];
	ht->buckets[key] = new_node;

	ht->count++;

	 if ((double)ht->count / ht->size >= LOAD_FACTOR) {
        ht_resize(ht);
    }
}
	
int ht_get_count(HashTable *ht, char* word) { // returns the count of a specified word, and 0 if not in the table
	int key = hash(word, ht->size);
    HashNode *current = ht->buckets[key];

    while (current != NULL) {
        if (strcmp(current->word, word) == 0) return current->count;
        current = current->next;
    }

    return 0;
}

void ht_free(HashTable *ht) {
	for(int i = 0; i < ht->size; i++) {
		HashNode *current = ht->buckets[i];
		while(current != NULL) {
			HashNode *next = current->next;
            free(current->word);
            free(current);
            current = next;
		}
		
	}
	free(ht->buckets);
	ht->buckets = NULL;
}