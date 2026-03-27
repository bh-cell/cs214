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


void recursive_traversal(char *path, FileSet *fs) {
    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror("opendir");
        return;
    }

    int path_len = strlen(path);

    struct dirent *de;

    while ((de = readdir(dir))) {

        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;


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

int is_word_char(char c) {
    return isalnum((unsigned char)c) || c == '-';
}

int main (int argc, char **argv) {
    FileSet fs;
    fileset_init(&fs);
    struct stat sb;


    for (int i = 1; i < argc; i++) {
        if (stat(argv[i], &sb) < 0) {
            perror("stat");
            fileset_free(&fs);
            return EXIT_FAILURE;
        }


        if (S_ISREG(sb.st_mode)) fileset_add(&fs, argv[i]);
        else if (S_ISDIR(sb.st_mode)) recursive_traversal(argv[i], &fs);
        else {
            perror("not a valid file or directory");
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < (&fs)->size; i++) {
        printf("table %d: %s\n", i, (&fs)->files[i]);
    }

    int file_count = (&fs)->size; 
    HashTable *tables = calloc(file_count, sizeof(HashTable));

    for (int i = 0; i < file_count; i++) {
        ht_init(&tables[i]);

        int fd = open(fs.files[i], O_RDONLY);
        if (fd < 0) {
            perror("open");
            continue;
        }

        char buf[BUFSIZE];
        char *word = NULL;
        int len = 0;
        int bytes;

        while ((bytes = read(fd, buf, BUFSIZE)) > 0) {
            int start = 0;

            for (int pos = 0; pos < bytes; pos++) {
                if (isspace((unsigned char)buf[pos])) {
                    if (start < pos) {
                        word = realloc(word, len + (pos - start) + 1);
                        int wpos = len;
                        for (int j = start; j < pos; j++) {
                            char c = tolower(buf[j]);
                            if (is_word_char(c)) word[wpos++] = c;
                        }

                        len = wpos;
                        word[len] = '\0';

                        if (len > 0) ht_add_word(&tables[i], word);

                        free(word);
                        word = NULL;
                        len = 0;
                    }

                    start = pos + 1;
                }
            }

            if (start < bytes) {

                word = realloc(word, len + (bytes - start) + 1);
                int wpos = len;

                for (int j = start; j < bytes; j++) {
                    char c = tolower(buf[j]);
                    if (is_word_char(c)) word[wpos++] = c;
                }

                len = wpos;
                word[len] = '\0';
            }
        }

        if (word != NULL && len > 0) {
            ht_add_word(&tables[i], word);
            free(word);
        }

        close(fd);
    }

    for (int i = 0; i < file_count; i++) {
        HashTable *table1 = &tables[i];
        for(int j = i+1; j < file_count; j++) {
            HashTable *table2 = &tables[j];
            HashTable vocab;
            ht_init(&vocab);

            for(int k = 0; k < table1->size; k++) {
                HashNode *current = table1->buckets[k];
                while(current != NULL) {
                    ht_add_word(&vocab, current->word);
                    current = current->next;
                }
            }

            for(int k = 0; k < table2->size; k++) {
                HashNode *current = table2->buckets[k];
                while(current != NULL)  {
                    ht_add_word(&vocab, current->word);
                    current = current->next;
                }
            }

            double KLD1 = 0;
            double KLD2 = 0;
            for(int k = 0; k < vocab.size; k++) {
                HashNode *current = vocab.buckets[k];
                while(current != NULL) {
                    double freq1 = (table1->count == 0) ? 0 : (double) ht_get_count(table1, current->word) / table1->count;
                    double freq2 = (table2->count == 0) ? 0 : (double) ht_get_count(table2, current->word) / table2->count;
                    double meanfreq = (freq1 == 0 && freq2 == 0) ? 0 : 0.5*(freq1+freq2);
                    KLD1 += (freq1 == 0 || meanfreq == 0) ? 0 : freq1 * log2(freq1 / meanfreq);
                    KLD2 += (freq2 == 0 || meanfreq == 0) ? 0 : freq2 * log2(freq2 / meanfreq);
                    current = current->next;
                }
            }

            double JSD = sqrt(0.5*KLD1 + 0.5*KLD2);
            // double total_word_count = table1->count + table2->count;
            printf("%.5f %s %s\n", JSD, fs.files[i], fs.files[j]);
            ht_free(&vocab);
        }

        ht_free(&tables[i]);
    }

    fileset_free(&fs); // make sure this is last line as it frees files array
    return EXIT_SUCCESS;
}