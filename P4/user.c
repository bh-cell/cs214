#include <string.h>
#include "user.h"

User users[MAX_CLIENTS];

int find_user(const char *name) {
    for(int i = 0; i < MAX_CLIENTS; i++) {
        if(users[i].active && strcmp(users[i].name, name) == 0) return i;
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