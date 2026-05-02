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
void send_fatal_err(int fd, int code, const char *desc);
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

void send_fatal_err(int fd, int code, const char *explanation) {
    char errbuf[256];
    build_err(errbuf, code, explanation);
    write(fd, errbuf, strlen(errbuf));
    remove_user(fd);
    close(fd);
}

void handle_nam(int fd, char *name) {
    char out[BUFSIZE];
    pthread_mutex_lock(&user_lock);

    int check = valid_name(name);

    if (check == -1) {
        build_err(out, 3, "Illegal character");

        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    } 
    else if(check == 0) {
        if(strlen(name) == 0) {
            build_err(out, 5, "Other error");
        } else {
            build_err(out, 4, "Too long");
        }
        
        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    }
    else if (find_user(name) != -1) {
        build_err(out, 1, "Name in use");
        
        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    }
    else {
        add_user(fd, name);
        build_msg(out, "#all", name, "Welcome to the chat!");
        
        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    }

    pthread_mutex_unlock(&user_lock);
}

void handle_set(int fd, char *status) {
    char out[BUFSIZE];
    char username[MAX_NAME_LEN];

    pthread_mutex_lock(&user_lock);

    int check = valid_status(status);

    if (check == -1) {
        build_err(out, 3, "Illegal character");
        
        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    }
    else if (check == 0) {
        build_err(out, 4, "Too long");
        
        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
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

                    if(write(users[i].fd, out, strlen(out)) <= 0) {
                        remove_user(users[i].fd);
                        close(users[i].fd);
                    }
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

    if (valid_chat_message(text) == -1) {
        build_err(out, 3, "Illegal character");
        
        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    }
    else if (valid_chat_message(text) == 0) {
        if(strlen(text) == 0) {
            build_err(out, 5, "Other error");
        } else {
            build_err(out, 4, "Too long");
        }

        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    }
    else if (strcmp(recipient, "#all") == 0) {
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (users[i].active) {
                build_msg(out, sender, "#all", text);
                
                if(write(users[i].fd, out, strlen(out)) <= 0) {
                    remove_user(fd);
                    close(fd);
                }
            }
        }
    }
    else {
        int idx = find_user(recipient);

        if (idx == -1) {
            build_err(out, 2, "Unknown recipient");
            
            if(write(fd, out, strlen(out)) <= 0) {
                remove_user(fd);
                close(fd);
            }
        }
        else {
            build_msg(out, sender, recipient, text);
            
            if(write(users[idx].fd, out, strlen(out)) <= 0) {
                remove_user(fd);
                close(fd);
            }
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
        
        if(write(fd, out, strlen(out)) <= 0) {
            remove_user(fd);
            close(fd);
        }
    }
    else {
        int idx = find_user(target);

        if (idx == -1) {
            build_err(out, 2, "Unknown recipient");
            
            if(write(fd, out, strlen(out)) <= 0) {
                remove_user(fd);
                close(fd);
            }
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
            
            if(write(fd, out, strlen(out)) <= 0) {
                remove_user(fd);
                close(fd);
            }
        }
    }

    pthread_mutex_unlock(&user_lock);
}

void *client_handler(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);

    while(1) {
        char header[64];
        int hlen = 0;
        int pipes = 0;

        // building header by reading one byte at a time until we get 3 pipes
        while (pipes < 3) {
            if (hlen >= sizeof(header) - 1) {
                send_fatal_err(client_fd, 0, "Unreadable");
                return NULL;
            }
            
            char c;
            int n = read(client_fd, &c, 1);
            if (n <= 0) {
                remove_user(client_fd);
                close(client_fd);
                return NULL;
            }
            if (c == '\n' || c == '\r') continue;

            header[hlen++] = c;

            // checking for proper formatting prior to body
            if (c == '|') {
                pipes++;

                if (pipes == 1 && !(hlen == 2 && header[0] == '1')) {
                    send_fatal_err(client_fd, 0, "Unreadable");
                    return NULL;
                }

                if (pipes == 2) {
                    int tlen = hlen - 3;
                    if (tlen != 3) {
                        send_fatal_err(client_fd, 0, "Unreadable");
                        return NULL;
                    }

                    for (int i = 2; i < 2 + tlen; i++) {
                        if (!isupper(header[i])) {
                            send_fatal_err(client_fd, 0, "Unreadable");
                            return NULL;
                        }
                    }
                }

                if (pipes == 3) {
                    int VERS_CODE_LEN = 6;
                    for (int i = VERS_CODE_LEN; i < hlen - 1; i++) {
                        if (!isdigit(header[i])) {
                            send_fatal_err(client_fd, 0, "Unreadable");
                            return NULL;
                        }
                    }
                }
            }
        }

        header[hlen] = '\0';

        // extracting body_len
        int body_len = -1;

        char *p1 = strchr(header, '|');
        char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;
        char *p3 = p2 ? strchr(p2 + 1, '|') : NULL;
        if (!p1 || !p2 || !p3) {
            send_fatal_err(client_fd, 0, "Unreadable");
            return NULL;
        }


        body_len = atoi(p2 + 1);

        if (body_len < 0 || body_len >= MAX_BODY) {
            send_fatal_err(client_fd, 0, "Unreadable");
            return NULL;
        }

        char body[MAX_BODY];
        int total = 0;
        while (total < body_len) {
            int n = read(client_fd, body + total, body_len - total);
            if (n <= 0) {
                remove_user(client_fd);
                close(client_fd);
                return NULL;
            }
            total += n;
        }
        body[body_len] = '\0';

        // checks that message has trailing pipe
        if (body_len > 0 && body[body_len - 1] != '|') {
            send_fatal_err(client_fd, 0, "Unreadable");
            return NULL;
        }


        
        // reassembling full message to parse
        char full[64 + MAX_BODY];
        snprintf(full, sizeof(full), "%s%s", header, body);

        ParsedMessage msg;
        if (!parse_message(full, &msg)) {
            send_fatal_err(client_fd, 0, "Unreadable");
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
        else {
            char sender[MAX_NAME_LEN];
            get_name_by_fd(client_fd, sender);
            if (strlen(sender) == 0) {
                char errbuf[256];
                build_err(errbuf, 5, "Other error");
                if(write(client_fd, errbuf, strlen(errbuf)) <= 0) {
                    remove_user(client_fd);
                    close(client_fd);
                }
                else {
                    continue;
                }
            }


            if (strcmp(msg.type, "SET") == 0) {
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
                    send_fatal_err(client_fd, 0, "Unreadable");
                    return NULL;
                }

                handle_msg(client_fd, recipient, text);
            }
            else {
                send_fatal_err(client_fd, 0, "Unreadable");
                return NULL;
            }
        }
    }
}

int main (int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }

    int port = atoi(argv[1]); // convert port number from args 

    if(port < 1 || port > 65535){
        fprintf(stderr, "Invalid port\n");
        return EXIT_FAILURE;
    }

    int server_fd = socket(AF_INET, SOCK_STREAM, 0); // create a streaming socket using IPv4/TCP
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET; // IPv4
    addr.sin_port = htons(port); // Host to Network Short: converts host byte order to TCP/IP network byte order (big endian)
    addr.sin_addr.s_addr = INADDR_ANY; // 0.0.0.0: used with bind to indicate a socket should listen for packets on all available network interfaces

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { // associate the socket with a port on the host using bind()
        perror("bind");
        exit(1);
    }

    if (listen(server_fd, MAX_CLIENTS) < 0) { // listen for incoming connection request using listen() (with max number of MAX_CLIENTS unanswered requests)
        perror("listen");
        exit(1);
    }

    printf("chatd listening on port %d...\n", port);

    while(1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);

        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &len); // receive and accept connection requests using accept() and return new socket fd for connection

        if (client_fd < 0) { 
            perror("accept");
            continue;
        }

        printf("New client connected: fd=%d\n", client_fd);

        int *pclient = malloc(sizeof(int));
        *pclient = client_fd;

        pthread_t tid;
        pthread_create(&tid, NULL, client_handler, pclient); // createa a thread for each client to run client_handlers concurrently
        pthread_detach(tid);
    }

    close(server_fd);
    return 0;
}
