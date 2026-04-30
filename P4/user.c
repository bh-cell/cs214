#include <string.h>
#include "user.h"
#include <ctype.h>

User users[MAX_CLIENTS];

void toLowerCase(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

int find_user(const char *name) {
    
    for(int i = 0; i < MAX_CLIENTS; i++) {
        char temp1[MAX_NAME_LEN];
        strcpy(temp1, users[i].name);
        char temp2[MAX_NAME_LEN];
        strcpy(temp2, name);
        toLowerCase(temp1);
        toLowerCase(temp2);
        if(users[i].active && strcmp(temp1, temp2) == 0) return i;
    }

    return -1;
}

int add_user(int fd, const char* name) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!users[i].active) {
            users[i].active = 1;
            users[i].fd = fd;
            strncpy(users[i].name, name, MAX_NAME_LEN);
            users[i].status[0] = '\0';
            return i;
        }
    }
    return -1;
}

void remove_user(int fd) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (users[i].active && users[i].fd == fd) {
            users[i].active = 0;
            break;
        }
    }
}

void set_status(int fd, const char *status) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (users[i].active && users[i].fd == fd) {
            strcpy(users[i].status, status);
            return;
        }
    }
}