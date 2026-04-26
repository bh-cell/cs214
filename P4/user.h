#ifndef USER_H
#define USER_H

#define MAX_CLIENTS 100
#define MAX_NAME_LEN 33
#define MAX_STATUS_LEN 65

typedef struct {
    int fd;
    int active; // 1 for active, 0 for inactive
    char name[MAX_NAME_LEN];
    char status[MAX_STATUS_LEN];
} User;

extern User users[MAX_CLIENTS];

int find_user(const char *name);
int add_user(int fd, const char *name);
void remove_user(int fd);
void set_status(int fd, const char *status);

#endif