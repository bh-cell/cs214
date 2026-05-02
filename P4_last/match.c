/*
 * When to close connection:
 *
 * YES — must close:
 *   - After sending OVER (game ended)
 *   - When a player disconnects during game (forfeit)
 *   - FAIL 10 Invalid
 *   - FAIL 21 Long Name
 *   - FAIL 22 Already Playing
 *   - FAIL 23 Already Open
 *   - FAIL 24 Not Playing
 *
 * NO — do NOT close:
 *   - FAIL 31 Impatient
 *   - FAIL 32 Pile Index
 *   - FAIL 33 Quantity
 *
 */
#include "match.h"
#include "game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>  
#include <errno.h>
#include <sys/select.h> 


//convert the board state to string
static void board_to_string(const GameState *g, char *buffer, size_t n) {
    snprintf(buffer, n, "%d %d %d %d %d", g->piles[0], g->piles[1], g->piles[2], g->piles[3], g->piles[4]);
}



void run_match(Player *p1, Player *p2) {
    GameState board_state;
    init_game(&board_state); // initialize the board


    int current_player = 1;
    char board[64];
    int game_over_or_not = 0;

    while (!game_over_or_not) {
        Player *cur = (current_player == 1) ? p1 : p2;
        Player *opp = (current_player == 1) ? p2 : p1;

        //send PLAY to both players
        board_to_string(&board_state, board, sizeof(board));
        ngp_send_play(p1->fd, current_player, board);
        ngp_send_play(p2->fd, current_player, board);



        // Extra Credit: asynchronous turn handling.
        // This loop repeatedly waits on select() to detect messages from either player. 
        //The turn only advances after the current player provides a valid MOVE. 
        // Opponent input is processed (e.g., impatient MOVE, disconnect) but does not end the turn.
        while (1) {
            fd_set rdsets; //store all socket fds
            FD_ZERO (&rdsets);
            FD_SET(cur->fd, &rdsets);
            FD_SET(opp->fd, &rdsets);

            int max = (cur->fd > opp->fd) ? cur->fd : opp->fd;
            int ready = select(max + 1, &rdsets, NULL, NULL, NULL); // block until either player's socket become readable

            if (ready < 0) { 
                // interrupted by signal -> retry
                if (errno == EINTR) {
                    continue;
                } else {
                    perror("Nimd: select");
                    close(cur->fd);
                    close(opp->fd);
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    return;
                }
            }

            // it's current player's turn, but select() tells that there's a message from opponent
            if (FD_ISSET(opp->fd, &rdsets)) { 
                NGPMsg opp_msg;
                int rc = ngp_read_msg(opp->fd, &opp_msg);

                if (rc == -1) {
                    //IO error
                    perror("Nimd: ngp_read_msg");
                    close(p1->fd);
                    close(p2->fd);
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    return;
                }

                if (rc == FAIL_INVALID) {
                    // framing error -> FAIL 10 Invalid
                    ngp_send_fail(opp->fd, FAIL_INVALID, "Invalid: Message cannot be read\n");
                    close(p1->fd);
                    close(p2->fd);
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    return;
                }

                if (rc == 1) { //if the other player disconnected/..., current player wins
                    int winner = current_player;
                    board_to_string(&board_state, board, sizeof(board));
                    ngp_send_over(p1->fd, winner, board, "Forfeit: disconnected");
                    ngp_send_over(p2->fd, winner, board, "Forfeit: disconnected");
                    close(p1->fd);
                    close(p2->fd);
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
 
                    return;
                }

                // send MOVE when it's not opponent's turn
                if (opp_msg.type == MSG_MOVE) {
                    ngp_send_fail(opp->fd, FAIL_IMPATIENT, "Impatient: not your turn");
                    continue; // continue and it's still current player's turn
                } else if(opp_msg.type == MSG_OPEN) {
                    ngp_send_fail(cur->fd, FAIL_ALREADY_OPEN, "ALREADY OPEN: OPEN sent more than once and not your turn\n"); 
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    close(p1->fd);
                    close(p2->fd);
                    return;
                } else { // send other type of message -> fault
                    ngp_send_fail(opp->fd, FAIL_INVALID, "Invalid: unexpected message and not your turn");
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    close(p1->fd);
                    close(p2->fd);
                    return;
                }

            }

            
            if (FD_ISSET(cur->fd, &rdsets)) {
                NGPMsg msg;
                int rm = ngp_read_msg(cur->fd, &msg);

                if (rm == -1){
                    // IO error
                    perror("nimd: ngp_read_msg");
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    close(p1->fd);
                    close(p2->fd);
                    return;
                    
                }

                if (rm == FAIL_INVALID) {
                    // framing error -> FAIL 10 Invalid
                    ngp_send_fail(cur->fd, FAIL_INVALID, "Invalid: Message cannot be read\n");
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    close(p1->fd);
                    close(p2->fd);
                    return;
                }

                if (rm == 1) { //if the current player disconnected/..., current player wins
                    int winner = (current_player == 1) ? 2 : 1;
                    board_to_string(&board_state, board, sizeof(board));
                    ngp_send_over(p1->fd, winner, board, "Forfeit: disconnected");
                    ngp_send_over(p2->fd, winner, board, "Forfeit: disconnected");
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    close(p1->fd);
                    close(p2->fd);
         
                    return;
                } 
                
                // 23 Already Open: This socket has already received an OPEN from it once
                if (msg.type == MSG_OPEN) {
                    ngp_send_fail(cur->fd, FAIL_ALREADY_OPEN, "ALREADY OPEN: OPEN sent more than once\n"); 
                    unregister_player(p1->fd);
                    unregister_player(p2->fd);
                    close(p1->fd);
                    close(p2->fd);
                    return;
                }
        
                //send something instead but not MOVE
                else if (msg.type != MSG_MOVE || msg.count != 2) {
                    ngp_send_fail(cur->fd, FAIL_INVALID, "Invalid: not MOVE");
                    
                    // int winner = (current_player == 1) ? 2 : 1;
                    // board_to_string(&board_state, board, sizeof(board));
                    // ngp_send_over(p1->fd, winner, board, "Forfeit: not MOVE");
                    // ngp_send_over(p2->fd, winner, board, "Forfeit: not MOVE"); do not finish the game
                    continue; 
                }


                //analyse fields
                char *end1, *end2;
                long pile_long = strtol(msg.fields[0], &end1, 10);
                long quantity_long = strtol(msg.fields[1], &end2, 10);

                //check if pile and cquantity only contain numbers
                if (*end1 != '\0') {
                    ngp_send_fail(cur->fd, FAIL_PILE_INDEX, "Pile index");
                    continue;
                }
                if (*end2 != '\0') {
                    ngp_send_fail(cur->fd, FAIL_QUANTITY, "Quantity");
                    continue;
                }


                //convert the string fields into integers
                int pile = (int)pile_long;
                int quantity = (int)quantity_long;

                //check if pile ranges in [0,4]
                if (pile < 0 || pile >= 5) {
                    ngp_send_fail(cur->fd, FAIL_PILE_INDEX, "Pile index");
                    continue;
                }

                //check if quantity id invalid
                if(quantity <= 0 || quantity > board_state.piles[pile]) {
                    ngp_send_fail(cur->fd, FAIL_QUANTITY, "Quantity");
                    continue;
                }


                //apply MOVE
                apply_move(&board_state, pile, quantity);

                //determine whether the game is over (all piles = 0)
                if (is_game_over(&board_state)) {

                    //if the game is over -> send OVER to each other
                    board_to_string(&board_state, board, sizeof(board));
                    ngp_send_over(p1->fd, current_player, board, "");
                    ngp_send_over(p2->fd, current_player, board, "");
                    game_over_or_not = 1;
                } else { // if not, switch and continue
                    current_player = 3 - current_player;
                }
                break;
            }
        }
    }
    close(p1->fd);
    close(p2->fd);

    
}