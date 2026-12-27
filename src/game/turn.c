/* One turn of the game. */
#include <stdint.h>
#include <string.h>

#include "state.h"
#include "rules.h"
#include "turn.h"

/* Takes TILES_USED tiles from the bag to the rack. */
void draw_tiles(void)
{
    uint8_t n, i, r, *p;

    if (BAG_COUNT && TILES_USED) {
        if (TILES_USED > BAG_COUNT)
            TILES_USED = BAG_COUNT;
        n = TILES_USED;
        for (i = 0; i != n; ++i) {
            do
                r = rnd(BAG_COUNT);
            while (!r || r > BAG_COUNT);
            WORD[i] = bag_take(r);
        }
        for (i = 0; i != n; ++i) {
            ++RACK_COUNT;
            for (p = RACK; *p; ++p)
                if (p == RACK + 6)
                    return;
            *p = WORD[i];
        }
        SLOT(SLOT_MOVE) = 0;
    }
    TILES_USED = 0;
}

/* A computer without a move changes all but its blanks and its S. 1: it did. */
uint8_t tiles_change(void)
{
    uint8_t i, *p = WORK;

    if (BAG_COUNT < 8)
        return 0;
    USED = 7;
    for (i = 7; i; --i, ++p)
        if (*p != ' ' && *p != 'S') {
            bag_return(*p & 0x7F);
            *p |= 0x80;
        }
    rack_keep_unused();
    draw_tiles();
    return 1;
}

/* Starts at the letter after the one that the last search ended in. */
uint8_t computer_search(void)
{
    uint8_t r;

    search_begin();
    ROUNDS = 1;
    SLOT(SLOT_GOAL) = T_GOAL[LEVEL - 1];
    work_copy();
    if (dict_seek(D_LETTER))
        dict_restart();
    dict_word();
    r = search();
    FLAGS &= 0x7F;
    return r;
}

void computer_move(void)
{
    DIR = SAVED_DIR = BEST_DIR;
    ROW = SAVED_ROW = BEST_ROW;
    COL = SAVED_COL = BEST_COL;
    WORD_LEN = BEST_LEN;
    memcpy(WORD, text_buffer(BEST_BUFFER), WORD_LEN);
    move_check();
}

/* --- for calls from the other bank ----------------------------------------- */

void rnd_far(void)
{
    far_value = rnd(far_value);
}

void bag_return_far(void)
{
    bag_return(far_value);
}

/* Slot slot_a is 0 equal to, 1 more than, 2 less than slot slot_b. */
uint8_t slots_order(void)
{
    uint8_t equal;

    if (slots_less(slot_a, slot_b, &equal))
        return 2;
    return equal ? 0 : 1;
}
