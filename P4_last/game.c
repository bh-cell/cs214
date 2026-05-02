#include "game.h"
#include <string.h> //memcpy

void init_game(GameState *g) { //set the initial value for the game
    int init[5] = {1, 3, 5, 7, 9};
    memcpy(g->piles, init, sizeof(init));
}

int is_move_valid(const GameState *g, int pile, int quantity) { //check whether this move is valid
    
    //1. The index of pile must in [0, 4]
    if (pile < 0 || pile >= 5) return 0;

    //2. Take at least one
    if (quantity < 1) return 0;

    //3. Cannot take more than the remaining quantity in this pile
    if (quantity > g->piles[pile]) return 0;

    return 1;
}

void apply_move(GameState *g, int pile, int quantity) { // update after taking stones
    g->piles[pile] = g->piles[pile] - quantity;
}

int is_game_over(const GameState *g) {
    for (int i = 0; i < 5; i++) {
        if (g->piles[i] > 0) return 0;
    }
    return 1; // all piles = 0, game is over
}