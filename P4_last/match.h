#ifndef MATCH_H
#define MATCH_H

#include "game.h"
#include "protocol.h"
#include "player.h"

// #define MAX_NAME_LEN 75

// typedef enum {
//     STATE_NEW,       // just connected, not OPEN yet
//     STATE_WAITING,   // sent OPEN, waiting for matching
//     STATE_PLAYING    // already in a match (only this will be in the active_players[])
// } PlayerState;

// typedef struct {
//     int fd;           
//     char name[MAX_NAME_LEN]; 
//     PlayerState state;   
// } Player;

void run_match(Player *p1, Player *p2);

#endif