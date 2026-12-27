/* Bank rules: the rules of the game and the computer's search. No function
 * here draws. A result of 1 stands for the original's carry flag. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

uint8_t rnd(uint8_t n);                 /* 0 to n */
void board_clear(void);
void bag_fill(void);
void bag_return(uint8_t letter);
uint8_t bag_take(uint8_t n);

void player_get(void);                  /* the record of CURRENT to PLAYER */
void player_put(void);
void work_copy(void);                   /* the rack to WORK */
void work_unmark(void);
uint8_t work_mark(uint8_t letter);      /* 1: the letter is not there */
void rack_keep_unused(void);

void line_find(void);                   /* DIR, ROW, COL to LINE and POS */
void line_limits(void);
void place_restore(void);
#define line_cell(n) (VP(LINE_CELLS)[(uint8_t)(n)])

uint8_t move_check(void);               /* 1: the word cannot go there */
uint8_t word_alone(void);
void move_words(void);
uint8_t words_check(void);              /* 1: a word is not in the dictionary */
void move_score(void);
void move_commit(void);
uint8_t tiles_missing(void);

void dict_restart(void);
uint8_t dict_seek(uint8_t before);      /* the first word after this letter's */
void dict_word(void);
uint8_t dict_next_word(void);
uint8_t dict_next_ending(void);         /* 1: the word has no more */
uint8_t slots_less(uint8_t a, uint8_t b, uint8_t *equal);

/* Main memory. It goes down by 2 with each better move, and with the level it is
 * LIMIT. */
extern uint8_t patience;
void search_begin(void);
uint8_t search(void);                   /* 1: the game ends here */

/* Main memory. dict_map puts a bank of the dictionary where DICT(address) is. */
#ifdef HOST
extern const uint8_t *dict_base;
#define DICT(a) (dict_base + ((a) & 0x3FFF))
#else
#define DICT(a) ((const uint8_t *)((a) & 0x3FFF))
#endif
void dict_map(uint8_t second);

/* The search calls these. search_poll: 0 go on, 1 end the game, 2 pass. */
uint8_t search_poll(void);
void search_show_word(void);
void search_show_place(void);

#endif
