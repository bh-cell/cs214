#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include "hashTable.h"
#include "fileset.h"

#define DEFAULT_SIZE 10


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

    

    // int file_count = 5; // number of files (to be implemented);
    // HashNode*** tables = calloc(file_count, sizeof(HashNode**));

    // for (int i = 0; i < file_count; i++) {
    //     tables[i] = calloc(DEFAULT_SIZE, sizeof(HashNode*));
    // }


    fileset_free(&fs); // make sure this is last line as it frees files array
    return EXIT_SUCCESS;
}