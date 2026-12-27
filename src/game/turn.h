/* Bank rules: the parts of a turn that are not the screen's. */
#ifndef TURN_H
#define TURN_H

#include <stdint.h>

void draw_tiles(void);
uint8_t tiles_change(void);
uint8_t computer_search(void);          /* 1: the game ends */
void computer_move(void);               /* the best move, ready for the board */

/* Main memory: arguments and results of the functions below. */
extern uint8_t far_value, slot_a, slot_b;
void rnd_far(void);
void bag_return_far(void);
uint8_t slots_order(void);

#endif
