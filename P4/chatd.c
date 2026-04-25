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

#define MAX_CLIENTS 100
#define NAME_LEN 33
#define STATUS_LEN 65
#define MSG_LEN 200


typedef struct {
    int fd;
    int active;
    char name[NAME_LEN];
    char status[STATUS_LEN];
} User;

User users[MAX_CLIENTS];
pthread_mutex_t user_lock = PTHREAD_MUTEX_INITIALIZER;



void *client_handler(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);

    char buffer[1024];

    while(1) {
        memset(buffer, 0, sizeof(buffer));

        int n = read(client_fd, buffer, sizeof(buffer)-1);
        if (n <= 0) {
            printf("Client disconnected\n");
            close(client_fd);
            return NULL;
        }

        printf("Received: %s\n", buffer);

        // echo back for now
        write(client_fd, buffer, n);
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
