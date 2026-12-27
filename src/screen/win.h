/* Windows, texts and keys, as the original's library has them. Windows,
 * messages, prompts and key filters have the original's numbers, from 1. */
#ifndef WIN_H
#define WIN_H

#include <stdint.h>

void win_begin(void);           /* takes the tables from the glyphs' region */

void win_select(uint8_t n);
void win_clear(void);
void win_open(uint8_t n);       /* selects and clears */
void win_title(const uint8_t *cells);
extern uint8_t win_now;

void go_to(uint8_t row, uint8_t column);       /* nothing when it is outside */
extern uint8_t at_row, at_column;
void at_get(void);                          /* the place, in at_row and at_column */
void go_left(void);
void go_right(void);
void go_up(void);
void go_down(void);

void put_glyph(uint8_t n);      /* stays at its place */
void put(uint8_t c);
void put_line(void);
void message(uint8_t n);
void message_centred(uint8_t n);
uint8_t message_length(uint8_t n);
uint8_t message_at(uint8_t n, uint8_t i);   /* character i, from 1 */
void text_put(uint8_t n);       /* a text buffer */
void cursor(uint8_t on);

void pause(uint8_t n);          /* n * n * n * 21 T-states of the original */
void wait_or_key(uint8_t n);    /* frames */

extern uint8_t key_index;       /* place in the list of a filter, or a length */
extern uint8_t key_echo, key_click;
extern uint8_t time_ends;       /* the end of the time counts as key 2 */
uint8_t key_take(void);         /* a key that is down now, or 0 */
uint8_t key_get(uint8_t filter);
uint8_t key_place(uint8_t filter);      /* the cursor keys move the cursor */
void error_sound(void);
uint8_t ask(uint8_t prompt);
extern uint8_t *ask_buffer;

void clock_start(void);
void clock_stop(void);
void clock_draw(void);

#endif
