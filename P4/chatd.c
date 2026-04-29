#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <errno.h>
#include <string.h>
#include <unistd.h> 
#include <sys/types.h> 
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/wait.h>
#include <pthread.h>
#include <ctype.h>

#include "user.h"
#include "protocol.h"

#define BUFSIZE 256
#define MAX_BUFSIZE 65536

pthread_mutex_t user_lock = PTHREAD_MUTEX_INITIALIZER;

void get_name_by_fd(int fd, char *name_out);
void handle_nam(int fd, char *name);
void handle_set(int fd, char *status);
void handle_msg(int fd, char *recipient, char *text);
void handle_who(int fd, char *target);
void *client_handler(void *arg);

void get_name_by_fd(int fd, char *name_out) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (users[i].active && users[i].fd == fd) {
            strcpy(name_out, users[i].name);
            return;
        }
    }

    strcpy(name_out, "");
}

void handle_nam(int fd, char *name) {
    char out[BUFSIZE];
    pthread_mutex_lock(&user_lock);

    if (!valid_name(name)) {
        build_err(out, 3, "Illegal character");
        write(fd, out, strlen(out));
        write(fd, "\n", 1);
    }
    else if (find_user(name) != -1) {
        build_err(out, 1, "Name in use");
        write(fd, out, strlen(out));
        write(fd, "\n", 1);
    }
    else {
        add_user(fd, name);

        build_msg(out, "#all", name, "Welcome to the chat!");
        write(fd, out, strlen(out));
        write(fd, "\n", 1);
    }

    pthread_mutex_unlock(&user_lock);
}

void handle_set(int fd, char *status) {
    char out[BUFSIZE];
    char username[MAX_NAME_LEN];

    pthread_mutex_lock(&user_lock);

    if (!valid_status(status)) {
        build_err(out, 3, "Illegal character");
        write(fd, out, strlen(out));
        write(fd, "\n", 1);
    }
    else {
        get_name_by_fd(fd, username);

        set_status(fd, status);

        if (strlen(status) > 0) {
            char announce[BUFSIZE];
            snprintf(announce, sizeof(announce), "%s is now \"%s\"", username, status);

            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (users[i].active) {
                    build_msg(out, "#all", "#all", announce);
                    write(users[i].fd, out, strlen(out));
                    write(fd, "\n", 1);
                }
            }
        }
    }

    pthread_mutex_unlock(&user_lock);
}

void handle_msg(int fd, char *recipient, char *text) {
    char out[2*BUFSIZE];
    char sender[MAX_NAME_LEN];

    pthread_mutex_lock(&user_lock);

    get_name_by_fd(fd, sender);

    if (!valid_chat_message(text)) {
        build_err(out, 3, "Illegal character");
        write(fd, out, strlen(out));
        write(fd, "\n", 1);
    }
    else if (strcmp(recipient, "#all") == 0) {
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (users[i].active) {
                build_msg(out, sender, "#all", text);
                write(users[i].fd, out, strlen(out));
                write(fd, "\n", 1);
            }
        }
    }
    else {
        int idx = find_user(recipient);

        if (idx == -1) {
            build_err(out, 2, "Unknown recipient");
            write(fd, out, strlen(out));
            write(fd, "\n", 1);
        }
        else {
            build_msg(out, sender, recipient, text);
            write(users[idx].fd, out, strlen(out));
            write(fd, "\n", 1);
        }
    }

    pthread_mutex_unlock(&user_lock);
}

void handle_who(int fd, char *target) {
    char out[MAX_BUFSIZE];
    char sender[MAX_NAME_LEN];

    pthread_mutex_lock(&user_lock);

    get_name_by_fd(fd, sender);

    if (strcmp(target, "#all") == 0) {
        char body[65536] = "";

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (users[i].active) {
                strcat(body, users[i].name);

                if (strlen(users[i].status) > 0) {
                    strcat(body, ": ");
                    strcat(body, users[i].status);
                }

                strcat(body, "\n");
            }
        }

        int len = strlen(body);
        if (len > 0 && body[len-1] == '\n') {
            body[len-1] = '\0';
        }

        build_msg(out, "#all", sender, body);
        write(fd, out, strlen(out));
        write(fd, "\n", 1);
    }
    else {
        int idx = find_user(target);

        if (idx == -1) {
            build_err(out, 2, "Unknown recipient");
            write(fd, out, strlen(out));
            write(fd, "\n", 1);
        }
        else {
            char body[256];

            if (strlen(users[idx].status) > 0) {
                snprintf(body, sizeof(body), "%s: %s", users[idx].name, users[idx].status);
            }
            else {
                strcpy(body, "No status");
            }

            build_msg(out, "#all", sender, body);
            write(fd, out, strlen(out));
            write(fd, "\n", 1);
        }
    }

    pthread_mutex_unlock(&user_lock);
}

void *client_handler(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);

    char buffer[1024];

    while(1) {
        memset(buffer, 0, sizeof(buffer));

        int n = read(client_fd, buffer, sizeof(buffer) - 1);
        if (n <= 0) {
            close(client_fd);
            return NULL;
        }

        buffer[n] = '\0';   
        ParsedMessage msg;

        if (!parse_message(buffer, &msg)) {
            char errbuf[256];
            build_err(errbuf, 0, "Unreadable");
            write(client_fd, errbuf, strlen(errbuf));
            close(client_fd);
            return NULL;
        }

        if (strcmp(msg.type, "NAM") == 0) {
            char* name = msg.body;
            size_t len = strlen(name);

            if (len > 0 && name[len - 1] == '|') {
                name[len - 1] = '\0';
            }

            handle_nam(client_fd, name);
        }
        else if (strcmp(msg.type, "SET") == 0) {
            char* status = msg.body;
            size_t len = strlen(status);

            if (len > 0 && status[len - 1] == '|') {
                status[len - 1] = '\0';
            }

            handle_set(client_fd, status);
        }
        else if (strcmp(msg.type, "WHO") == 0) {
            char* who = msg.body;
            size_t len = strlen(who);

            if (len > 0 && who[len - 1] == '|') {
                who[len - 1] = '\0';
            }

            handle_who(client_fd, who);
        }
        else if (strcmp(msg.type, "MSG") == 0) {
            char recipient[64];
            char text[256];

            if (!parse_msg_body(msg.body, recipient, text)) {
                char errbuf[256];
                build_err(errbuf, 0, "Unreadable");
                write(client_fd, errbuf, strlen(errbuf));
                continue;
            }

            handle_msg(client_fd, recipient, text);
        }
        else {
            char errbuf[256];
            build_err(errbuf, 0, "Unreadable");
            write(client_fd, errbuf, strlen(errbuf));
        }
    }
}

int main (int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }

    int port = atoi(argv[1]);

    if(port < 1 || port > 65535){
        fprintf(stderr, "Invalid port\n");
        return EXIT_FAILURE;
    }

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("listen");
        exit(1);
    }

    printf("chatd listening on port %d...\n", port);

    while(1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);

        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &len); 

        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        printf("New client connected: fd=%d\n", client_fd);

        int *pclient = malloc(sizeof(int));
        *pclient = client_fd;

        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, pclient);
        pthread_detach(tid);
    }

    close(server_fd);
    return 0;
}
