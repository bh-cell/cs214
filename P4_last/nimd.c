
#include "protocol.h"
#include "match.h"

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <errno.h>
#include <string.h> //memset
#include <unistd.h> //close()
#include <sys/types.h> 
#include <sys/socket.h> //socket, bind, listen, accept
#include <netinet/in.h> // sockaddr_in 
#include <arpa/inet.h>  //inet_ntop()
#include <signal.h>
#include <sys/wait.h>

int waiting_count = 0;
int active_count = 0;
Player waiting_queue[MAX_PLAYERS_NUM];
Player active_players[MAX_PLAYERS_NUM];

void set_player_state_playing(int fd) {
    Player *p = find_player_by_fd(fd);
    if (p != NULL) {
        p->state = STATE_PLAYING;
    }
}

static void handle_client(int client_fd) { //start from OPEN
    NGPMsg msg;

    // read the first message (must be OPEN TYPE)
    int rc = ngp_read_msg(client_fd, &msg);

    if (rc == 1) { 
        // The client disconnects immediately after connection (EOF)
        printf("nimd: client disconnected before sending OPEN\n");
        close(client_fd);
        return;
    } else if (rc == -1) {
        // IO error
        perror("nimd: ngp_read_msg");
        close(client_fd);
        return;
    } else if (rc == FAIL_INVALID) {
        // framing error -> FAIL 10 Invalid
        ngp_send_fail(client_fd, FAIL_INVALID, "Invalid: Message cannot be read\n");
        close(client_fd);
        return;
    }

    // check the first one must be OPEN 
    if (msg.type == MSG_MOVE /* but not OPEN yet*/) {
        ngp_send_fail(client_fd, FAIL_NOT_PLAYING, "NOT_PLAYING: MOVE sent before playing (OPEN NAME)\n");
        close(client_fd);
        return;
    }

    if (msg.type != MSG_OPEN || msg.count != 1) {
        ngp_send_fail(client_fd, -1, "Expected OPEN"); // not sure whether it is count as 10 FAIL_INVALID
        close(client_fd);
        return;
    }

    // // 23 Already Open: This socket has already received an OPEN from it once
    // if (find_player_by_fd(client_fd) != NULL) {
    //     ngp_send_fail(client_fd, FAIL_ALREADY_OPEN, "ALREADY OPEN: OPEN sent more than once\n");
    //     close(client_fd);
    //     return;
    // }

    const char *name = msg.fields[0];

    // check the length of the name 
    if ((int)strlen(name) > 72) {
        ngp_send_fail(client_fd, FAIL_LONG_NAME, "Player name too long");
        close(client_fd);
        return;
    }

    //check if the playing is already playing (in a going-on match)
    if (is_name_playing(name)) {
        ngp_send_fail(client_fd, FAIL_ALREADY_PLAYING, "Already playing");
        close(client_fd);
        return;
    }

    printf("nimd: received OPEN from '%s' (fd=%d)\n", name, client_fd);
    
    register_player(client_fd, name);

    // go to the waiting queue or match directly if available

    // Situation A: No one is waiting currently → Join the queue directly and go back to WAIT
    if (waiting_count == 0) {
        if (enqueue_player(client_fd, name) != 0) { //0->enqueue success
            // the queue is full
            ngp_send_fail(client_fd, -1, "Server busy");
            close(client_fd);
            unregister_player(client_fd);
            return;
        }

        ngp_send_wait(client_fd);
        printf("nimd: '%s' is waiting for an opponent...\n", name);
        return;   // can't close here. This fd still needs to wait
    }

    // Situation B: Someone is already waiting → Take it out and match it into one round
    
    int p1_fd;
    char p1_name[MAX_NAME_LEN];
    // Player p1_obj;
    // Player p2_obj;
    // Player *p1 = &p1_obj;
    // Player *p2 = &p2_obj;
    
    if (dequeue_player(&p1_fd, p1_name, sizeof(p1_name)) != 0) { // Theoretically, it shouldn't happen.  size of an array name is not a size of a pointer
        ngp_send_fail(client_fd, -1, "Internal error");
        close(client_fd);
        unregister_player(client_fd);
        return;
    }
    // p1->fd = p1_fd;
    // strncpy(p1->name, p1_name, MAX_NAME_LEN - 1);
    // p2->fd = client_fd;
    // strncpy(p2->name, name, MAX_NAME_LEN - 1);
    Player *p1 = find_player_by_fd(p1_fd);
    Player *p2 = find_player_by_fd(client_fd);

    if (p1 == NULL || p2 == NULL) {
        // Theoretically, it shouldn't happen. If it does, just FAIL it to prevent any chaos
        ngp_send_fail(client_fd, -1, "Internal server error");
        close(client_fd);
        return;
    }
    printf("nimd: match start '%s' vs '%s'\n", p1->name, p2->name);
    set_player_state_playing(p1->fd);
    set_player_state_playing(p2->fd);

    // Send names to both parties
    // try to send NAME to first player
    // drop-before-NAME if disconnected
    if (ngp_send_name(p1->fd, 1, p2->name) < 0) {
        // p1 disconnects before receiving the NAME -> it is regarded as "disconnected before entering the game" and is directly droped
        printf("nimd: player '%s' disconnected before NAME\n", p1->name);
        close(p1->fd);
        unregister_player(p1->fd);
        // new player becomes waiting
        if (enqueue_player(p2->fd, p2->name) != 0) {
            ngp_send_fail(p2->fd, -1, "Server busy");
            close(p2->fd);
            unregister_player(p2->fd);
            return;
        }
        ngp_send_wait(p2->fd);
        printf("nimd: '%s' is waiting for an opponent (after drop).\n", p2->name);
        return;

    }

    // try to send NAME to second player
    if (ngp_send_name(p2->fd, 2, p1->name) < 0) {
    printf("nimd: drop '%s' (disconnected before NAME)\n", p2->name);
    close(p2->fd);
    unregister_player(p2->fd);

    // p1 goes back to the waiting queue 
    if (enqueue_player(p1->fd, p1->name) != 0) {
        ngp_send_fail(p1->fd, -1, "Server busy");
        close(p1->fd);
        unregister_player(p1->fd);
        return;
    }
    ngp_send_wait(p1->fd);
    printf("nimd: '%s' is waiting for an opponent (after drop)\n", p1->name);
    return;
    }

    // If both NAME are successful
    p1->state = STATE_PLAYING;
    p2->state = STATE_PLAYING;

    // start the game
    // run_match(p1, p2);
    // When the game is over, close the two sockets
    // close(p1->fd);
    // close(p2->fd);

    // concurrent game
    pid_t pid = fork();

    if (pid < 0) {
        // fork failed: send FAIL to both players and close
        ngp_send_fail(p1->fd, -1, "Server error: fork");
        ngp_send_fail(p2->fd, -1, "Server error: fork");
        close(p1->fd);
        close(p2->fd);
        unregister_player(p1->fd);
        unregister_player(p2->fd);
        return;
    }

    if (pid == 0) {
        // child process: run this game session
        // the child does not need global state like waiting_queue or active_players,
        // it only works with these two Player objects and their fds

        run_match(p1, p2);

        // run_match is responsible for closing fds;
        // calling close again here is safe but optional
        exit(0);
    }

    // parent process: does not participate in this game, continues to accept clients
    close(p1->fd);
    close(p2->fd);
    

    // return to main loop to accept new clients
    return;
    //note: The active_players/waiting_queue of global only makes sense in the parent process.
    //The child process merely gets copies of these two players and exits after it finishes playing.
        
}

// static void reap_children(int sig) {
//     (void)sig;
//     while (waitpid(-1, NULL, WNOHANG) > 0) {
//         // reap all ended child processes
//     }
// }

//nimd will use its first argument as its port number
int main (int argc, char **argv){
    // struct sigaction sa;
    // memset(&sa, 0, sizeof(sa));
    // sa.sa_handler = reap_children;
    // sigaction(SIGCHLD, &sa, NULL);
    signal(SIGCHLD, SIG_IGN);
    //SIGCHLD handler must be installed before any child processes may exit.
    //The handler runs automatically when a child finishes — not when the code reaches it.

    if (argc != 2){
        fprintf(stderr, " usage: %s <port>\n", argv[0]);
        return EXIT_FAILURE;
    }
    int port = atoi(argv[1]); //convert integer string into integer. if"abc",will return 0.  "123abc" will be 123, will not be detected
    if( port < 1 || port > 65535){
        fprintf(stderr, "Invalid port\n");
        return EXIT_FAILURE;
    }

    // socket(): create a socket for listening
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if( server_fd == -1){
        perror("socket");
        return EXIT_FAILURE;
    }
    // bind(): bind the socket to (IP, port)
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port); // htons(host to network short):turn into litte endian
    addr.sin_addr.s_addr = htonl(INADDR_ANY); //htonl(host to network long) INADDR_ANY -> listen for all local ips
    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1){ //should cast to struct sockaddr *(general type for IPv4 and IPv6)
        perror("bind");
        return EXIT_FAILURE;
    }

    // listen(): start listening the socket
    if( listen(server_fd, MAX_PLAYERS_NUM) == -1){
        perror("listen");
        return EXIT_FAILURE;
    }
    printf("nimd listening on port %d...\n", port);


    // accept()
    while(1){
        struct sockaddr_in client_address;
        socklen_t client_addr_len = sizeof(client_address);
        // blocking(waiting) until receiving an connection 
        int client_fd = accept(server_fd, (struct sockaddr *)&client_address, &client_addr_len);  //(int, out, in/out)
        if (client_fd == -1){
            perror("accept");
            continue; //If accept fails, there is no need to exit the entire program. Just wait for the next one
        }
        char ip_string[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_address.sin_addr, ip_string, sizeof(ip_string));// turn binary ip address into stirng
        printf("New connection from %s:%d\n", ip_string, ntohs(client_address.sin_port)); //All port numbers must be big-endian when transmitted over the network. But our computer is littele-endian
        //..
        handle_client(client_fd);
    }
    //Theoretically, it wouldn't have come this far
    close(server_fd);
    return 0;
}