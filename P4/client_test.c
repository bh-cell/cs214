#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <pthread.h>
#include <ctype.h>

#include "protocol.h"

#define BUFSIZE 256

int sock_fd;

void *recv_thread(void *arg);
void send_loop(void);


void *recv_thread(void *arg) {
    while (1) {
        // read header byte by byte until 3 pipes
        char header[64];
        int hlen = 0;
        int pipes = 0;

        while (pipes < 3) {
            char c;
            int n = read(sock_fd, &c, 1);
            if (n <= 0) {
                printf("Disconnected from server\n");
                exit(0);
            }
            header[hlen++] = c;
            if (c == '|') pipes++;
        }
        header[hlen] = '\0';

        
        char *p1 = strchr(header, '|');
        char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;
        char *p3 = p2 ? strchr(p2 + 1, '|') : NULL;
        if (!p1 || !p2 || !p3) {
            printf("Malformed message from server\n");
            exit(0);
        }

        int body_len = atoi(p2 + 1);


        char body[MAX_BODY];
        int total = 0;
        while (total < body_len) {
            int n = read(sock_fd, body + total, body_len - total);
            if (n <= 0) {
                printf("Disconnected from server\n");
                exit(0);
            }
            total += n;
        }
        body[body_len] = '\0';

        
        char full[64 + MAX_BODY];
        snprintf(full, sizeof(full), "%s%s", header, body);

        ParsedMessage msg;
        if (!parse_message(full, &msg)) {
            printf("Malformed message from server\n");
            continue;
        }

        
        char *body_str = msg.body;
        int blen = strlen(body_str);
        if (blen > 0 && body_str[blen - 1] == '|') {
            body_str[blen - 1] = '\0';
        }

        // display
        if (strcmp(msg.type, "MSG") == 0) {
        char sender[64] = "";
        char recipient[64] = "";
        char text[MAX_BODY] = "";

        
        char *f1 = msg.body;
        char *f2 = strchr(f1, '|');
            if (f2) {
                strncpy(sender, f1, f2 - f1);
                char *f3 = strchr(f2 + 1, '|');
                if (f3) {
                    strncpy(recipient, f2 + 1, f3 - (f2 + 1));
                    strncpy(text, f3 + 1, strlen(f3 + 1));
                    // strip trailing |
                    int tlen = strlen(text);
                    if (tlen > 0 && text[tlen-1] == '|') text[tlen-1] = '\0';

                    if (strcmp(sender, "#all") == 0) {
                        // server message
                        printf("  [server]: %s\n", text);
                    } else if (strcmp(recipient, "#all") == 0) {
                        // broadcast message
                        printf("  %s: %s\n", sender, text);
                    } else {
                        // private message
                        printf("  [private] %s: %s\n", sender, text);
                    }
                }
            }
        }
        else if (strcmp(msg.type, "ERR") == 0) {
            printf("  Error: %s\n", msg.body);
        }
    }
    return NULL;
}


void send_loop(void) {
    char input[BUFSIZE];

    while (1) {
        if (fgets(input, sizeof(input), stdin) == NULL) {
            // stdin closed, disconnect
            close(sock_fd);
            exit(0);
        }

        // strip trailing newline
        int len = strlen(input);
        if (len > 0 && input[len - 1] == '\n') input[len - 1] = '\0';
        if (strlen(input) == 0) continue;

        char out[MAX_BODY];

        if (input[0] == '/') {
            // SET status: /status
            char *status = input + 1;
            int body_len = strlen(status) + 1;
            snprintf(out, sizeof(out), "1|SET|%d|%s|", body_len, status);
            write(sock_fd, out, strlen(out));
        }
        else if (input[0] == '?' && input[1] == '\0') {
            // WHO #all: ?
            snprintf(out, sizeof(out), "1|WHO|5|#all|");
            write(sock_fd, out, strlen(out));
        }
        else if (input[0] == '?') {
            // WHO specific user: ?name
            char *target = input + 1;
            int body_len = strlen(target) + 1;
            snprintf(out, sizeof(out), "1|WHO|%d|%s|", body_len, target);
            write(sock_fd, out, strlen(out));
        }
        else if (input[0] == '@') {
            // private MSG: @name message
            char *space = strchr(input, ' ');
            if (!space) {
                printf("Usage: @name message\n");
                continue;
            }
            char recipient[64] = "";
            strncpy(recipient, input + 1, space - (input + 1));
            char *text = space + 1;

            // body: |recipient|text|
            int body_len = 1 + strlen(recipient) + 1 + strlen(text) + 1;
            snprintf(out, sizeof(out), "1|MSG|%d||%s|%s|", body_len, recipient, text);
            write(sock_fd, out, strlen(out));
        }
        else {
            // broadcast MSG to #all
            int body_len = 1 + strlen("#all") + 1 + strlen(input) + 1;
            snprintf(out, sizeof(out), "1|MSG|%d||#all|%s|", body_len, input);
            write(sock_fd, out, strlen(out));
        }
    }
}



int main (int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <name> <host> <port?\n", argv[0]);
        exit(1);
    }

    char *name = argv[1];
    char *host = argv[2];
    int port = atoi(argv[3]);

    if (port < 1 || port > 65535) {
        fprintf(stderr, "Invalid port\n");
        exit(1);
    }

    // connecting to server
    struct sockaddr_in addr;
    struct hostent *he = gethostbyname(host);
    if (!he) {
        fprintf(stderr, "Unknown host: %s\n", host);
        exit(1);
    }
    

    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        exit(1);
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    memcpy(&addr.sin_addr, he->h_addr_list[0], he->h_length);

    if (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        exit(1);
    }

    
    char nam_msg[BUFSIZE];
    int name_len = strlen(name) + 1;
    sprintf(nam_msg, "1|NAM|%d|%s|", name_len, name);
    write(sock_fd, nam_msg, strlen(nam_msg));

    pthread_t tid;
    pthread_create(&tid, NULL, recv_thread, NULL);
    pthread_detach(tid);

    send_loop();

    close(sock_fd);
    return 0;
}