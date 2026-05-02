#ifndef GAME_H
#define GAME_H

typedef struct{
    int piles[5];
}GameState; 

void init_game(GameState *g);
int is_move_valid(const GameState *g, int pile, int quantity);
void apply_move(GameState *g, int pile, int quantity);
int is_game_over(const GameState *g);

#endif