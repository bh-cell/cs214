#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "match.h"
#include "player.h"



// typedef struct {
//     int fd;
//     char name[MAX_NAME_LEN];
//     PlayerState state;
// } Player;


int is_name_playing(const char *name) {
    for (int i = 0; i < active_count; i++) {
        // printf("check is_name_playing(%s): i=%d, name=%s, state=%d\n",name, i, active_players[i].name, active_players[i].state);

        if (strcmp(active_players[i].name, name) == 0 && active_players[i].state == STATE_PLAYING) {
            return 1; // already existed (playing) If the client sends OPEN with a name that is already used by a player in an on-going game
        }   
    }
    return 0; // not existed
}
int register_player(int fd, const char *name) { //Add: Register a new player (called after successful OPEN)
    if (active_count >= MAX_PLAYERS_NUM) {
        return -1; // whereas backlog is full
    }

    active_players[active_count].fd = fd;

    strncpy(active_players[active_count].name, name, MAX_NAME_LEN - 1); //name[MAX_NAME_LEN]->out of boundary
    active_players[active_count].name[MAX_NAME_LEN - 1] = '\0';

    active_players[active_count].state = STATE_WAITING;
    active_count++;
    active_players[active_count++].has_opened = 1;
    return 0;
}
void unregister_player(int fd) { //Delete: Remove when the player disconnects or the game ends
    for (int i = 0; i < active_count; i++) {
        if (active_players[i].fd == fd) {
            active_players[i] = active_players[active_count - 1]; // the last one replace the deleted one-> avoid overall movement
            active_count--;
            active_players[active_count].has_opened = 0;
            return;
        }
    }
}
int enqueue_player(int fd, const char *name) { //after successful OPEN, but not yet matched
    if (waiting_count >= MAX_PLAYERS_NUM) {
        return -1;  // the waiting queue is full
    }
    waiting_queue[waiting_count].fd = fd;
    strncpy(waiting_queue[waiting_count].name, name, MAX_NAME_LEN - 1);
    waiting_queue[waiting_count].name[MAX_NAME_LEN - 1] = '\0';
    waiting_queue[waiting_count].state = STATE_WAITING;

    waiting_count++;
    return 0;
}
int dequeue_player(int *fd_out, char *name_out, size_t name_size) {
    if (waiting_count == 0) {
        return -1;
    }

    *fd_out = waiting_queue[0].fd;
    strncpy(name_out, waiting_queue[0].name, name_size - 1); // name_out is a pointer, so does the name; size of the target space(name_out) -1
    name_out[name_size - 1] = '\0';

    // Move all elements forward by one position as a whole
    for (int i = 1; i < waiting_count; i++) {
        waiting_queue[i - 1] = waiting_queue[i];
    }

    waiting_count--;
    return 0;
}

Player* find_player_by_fd(int fd)
{
    for (int i = 0; i < active_count; i++) {
        if (active_players[i].fd == fd) {
            return &active_players[i];
        }
    }
    return NULL;
}