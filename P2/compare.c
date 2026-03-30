#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <ctype.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <math.h>
#include "hashTable.h"
#include "fileset.h"

#define DEFAULT_SIZE 10
#define BUFSIZE 128

int has_txt_suffix(char* file_name) {
    int len = strlen(file_name);
    if (len < 4) return 0;
    return strcmp(file_name + (len - 4), ".txt") == 0;

}

int is_word_char(char c) {
    return isalnum((unsigned char)c) || c == '-';
}


void recursive_traversal(char *path, FileSet *fs) {
    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror("opendir");
        return;
    }

    int path_len = strlen(path);

    struct dirent *de;

    while ((de = readdir(dir))) {

        if (de->d_name[0] == '.') {
            continue;
        } 


        int name_len = strlen(de->d_name);
        char *file_path = malloc(path_len + name_len + 2);

        memcpy(file_path, path, path_len);
        file_path[path_len] = '/';
        memcpy(file_path + path_len + 1, de->d_name, name_len + 1);

        struct stat sb;
        if (stat(file_path, &sb) == -1) {
            perror("stat");
            free(file_path);
            continue;
        }

        if (S_ISDIR(sb.st_mode)) {
            recursive_traversal (file_path, fs);
        } else if (S_ISREG(sb.st_mode) && has_txt_suffix(de->d_name)) {
            fileset_add(fs, file_path);
        }

        free(file_path);
    }

    closedir(dir);

}

// returns 0 on success, -1 on error
int build_fileset(FileSet *fs, int argc, char **argv) {

    struct stat sb;

    int wrong_file = 0;

    for (int i = 1; i < argc; i++) {
        if (stat(argv[i], &sb) < 0) {
            perror(argv[i]);
            wrong_file = 1;
            continue;
        }

        if (strstr(argv[i], "/.") != NULL) continue;
        
        if (S_ISREG(sb.st_mode)) {
            fileset_add(fs, argv[i]);
        }
        else if (S_ISDIR(sb.st_mode)) {
            recursive_traversal(argv[i], fs);
        }
        else {
            fprintf(stderr, "%s: not a valid file or directory\n", argv[i]);
            return -1;
        }
    }

    if (wrong_file) return -1;

    return 0;
}

void record_file_words (HashTable *table, const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return;
    }

    char buf[BUFSIZE];
    char *word = NULL;
    int len = 0;
    int bytes;

    while ((bytes = read(fd, buf, BUFSIZE)) > 0) {
        int start = 0;

        for (int pos = 0; pos < bytes; pos++) {
            if (isspace((unsigned char)buf[pos])) { // check for whitespace separating words
                if (start < pos) {
                    word = realloc(word, len + (pos - start) + 1);

                    if(word == NULL) {
                        fprintf(stderr, "memory allocation failed\n");
                        exit(EXIT_FAILURE);
                    }

                    int wpos = len;
                    for (int j = start; j < pos; j++) { // check if each char in the word is a letter, number, or hyphen
                        char c = tolower(buf[j]);
                        if (is_word_char(c)) word[wpos++] = c;
                    }

                    len = wpos;
                    word[len] = '\0';

                    if (len > 0) ht_add_word(table, word); // If word has valid characters, add to table

                    free(word);
                    word = NULL;
                    len = 0;
                }

                start = pos + 1;
            }
        }

        if (start < bytes) { // check if buffer is full before word was finished reading

            word = realloc(word, len + (bytes - start) + 1);

            if(word == NULL) {
                fprintf(stderr, "memory allocation failed\n");
                exit(EXIT_FAILURE);
            }

            int wpos = len;

            for (int j = start; j < bytes; j++) { // save the part of the word being read before buffer was full
                char c = tolower(buf[j]);
                if (is_word_char(c)) word[wpos++] = c;
            }

            len = wpos;
            word[len] = '\0';
        }
    }

    if (word != NULL && len > 0) { // Add the last word to the table since there might not be whitespace at the end, if it exists.
        ht_add_word(table, word);
    }

    free(word);

    close(fd);
}

double compute_jsd(HashTable *table1, HashTable *table2) {
    HashTable vocab; // Keep track of all words in both files
    ht_init(&vocab);

    // Add all words in file 1 to vocab
    for(int k = 0; k < table1->size; k++) {
        HashNode *current = table1->buckets[k];
        while(current != NULL) {
            ht_add_word(&vocab, current->word);
            current = current->next;
        }
    }

    // Add all words in file 2 to vocab
    for(int k = 0; k < table2->size; k++) {
        HashNode *current = table2->buckets[k];
        while(current != NULL)  {
            ht_add_word(&vocab, current->word);
            current = current->next;
        }
    }

    double KLD1 = 0; // Kullbeck-Leibler Divergence for file 1
    double KLD2 = 0; // Kullbeck-Leibler Divergence for file 2
    for(int k = 0; k < vocab.size; k++) {
        HashNode *current = vocab.buckets[k];
        while(current != NULL) {
            double freq1 = (table1->count == 0) ? 0 : (double) ht_get_count(table1, current->word) / table1->total_word_count;
            double freq2 = (table2->count == 0) ? 0 : (double) ht_get_count(table2, current->word) / table2->total_word_count;
            double meanfreq = 0.5*(freq1+freq2);
            KLD1 += (freq1 == 0) ? 0 : freq1 * log2(freq1 / meanfreq);
            KLD2 += (freq2 == 0) ? 0 : freq2 * log2(freq2 / meanfreq);
            current = current->next;
        }
    }

    ht_free(&vocab);
    return sqrt(0.5*KLD1 + 0.5*KLD2); // Jensen-Shannon distance
}


int main (int argc, char **argv) {

    FileSet fs;
    fileset_init(&fs);

    int build_fileset_flag;
    
    build_fileset_flag = build_fileset(&fs, argc, argv);

    int file_count = fs.size; 

    if (file_count < 2) { // print an error if there are less than 2 files for comparison
        fprintf(stderr, "Too few files\n");
        exit(EXIT_FAILURE); 
    }

    HashTable *tables = calloc(file_count, sizeof(HashTable));

    if (tables == NULL) {
        fprintf(stderr, "memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    // reading through all files and recording words in each file
    for (int i = 0; i < file_count; i++) {
        ht_init(&tables[i]);
        record_file_words(&tables[i], fs.files[i]);
    }

    // computing JSD between all pairs
    for (int i = 0; i < file_count; i++) {
        for (int j = i + 1; j < file_count; j++) {
            double JSD = compute_jsd(&tables[i], &tables[j]);
            printf("%.4f %s %s\n", JSD, fs.files[i], fs.files[j]);
        }
        ht_free(&tables[i]);
    }

    free(tables);
    fileset_free(&fs);

    if (build_fileset_flag) return EXIT_FAILURE;

    return EXIT_SUCCESS;
}

