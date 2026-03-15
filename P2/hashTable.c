#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef struct HashNode {
    int count;
    char* word;
    struct HashNode* next;
} HashNode;

static HashNode** table = NULL;
static int table_fullness = 0, table_size = 4;

int hash(char* str) {
    unsigned long long hash = 0;
	int len = (int) strlen(str);
    for (int i = 0; i < len; i++)
        hash += str[i] * pow(31, len - (i + 1));
    return hash % table_size;
}

void resize() {
	int old_table_size = table_size;
	table_size *= 2;

	HashNode** new_table = calloc(table_size, sizeof(HashNode*));
	for(int i = 0; i < old_table_size; i++) {
		HashNode* current = table[i];
		while(current != NULL) {
			HashNode* next = current->next;
			int key = hash(current->word);
			HashNode* old = new_table[key];
			new_table[key] = current;
			current->next = old;
			current = next;
		}
	}

	free(table);
	table = new_table;
}

void add(char* word) {
	int key = hash(word);
	HashNode* current = table[key]; 
	HashNode* prev = NULL; 

	while(current != NULL && strcmp(current->word, word) != 0) {
		prev = current;
		current = current->next;
	}

	if(current != NULL) {
		current->count += 1;
	} 
	else {
		table_fullness++;
		HashNode* new =	malloc(sizeof(HashNode));
		new->word = malloc(strlen(word) + 1);
		strcpy(new->word, word);
		new->count = 1;
		new->next = table[key];
		table[key]->next = new;
		if(table_fullness >= table_size/2) resize();
	}
}
	

int retrieve(char* word) {
	int key = hash(word);
	if(table[key] != NULL) {
		HashNode* current = table[key]; 
		while(current != NULL && strcmp(current->word, word) != 0) {
			current = current->next;
		}

		if(current == NULL) {
			return -1;
		} 
		else {
			return current->count;
		}

	}
	else {
		return -1;
	}
}

void free_table() {
	for(int i = 0; i < table_size; i++) {
		HashNode* current = table[i];
		while(current != NULL) {
			HashNode* save = current;
			current = current->next;
			free(save->word);
			save->word = NULL;
			free(save);
			save = NULL;
		}
		
	}
	free(table);
	table = NULL;
}