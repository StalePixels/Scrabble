/* Main memory: the state, what draws, the interrupt, and the calls between the
 * two banks. */
#ifndef CORE_H
#define CORE_H

#include <stdint.h>

#define RULES_BANK   16
#define SCREEN_BANK  17

/* --- drawing on Layer 2 --- */
enum { FONT_BOARD, FONT_TITLE, FONT_TEXT };
#define GLYPH_BOARD_CURSOR 8

typedef struct {
    uint8_t width, height;      /* of a glyph */
    uint8_t first;              /* pixels in the first byte of a row */
    uint8_t row;                /* bytes of a finished row */
    uint8_t count;
    uint8_t split;              /* glyphs in the first picture */
    uint8_t page[2];
    uint16_t at[2];
} font_t;
extern font_t fonts[3];

void fonts_find(void);
void glyph_draw(uint8_t font, uint8_t n, uint8_t x, uint8_t y);    /* n from 1 */
/* A glyph in a sprite pattern of 16 x 16, in main memory. */
extern uint8_t pattern[256];
void glyph_copy(uint8_t font, uint8_t n, uint8_t *to, uint8_t stride);
void rect_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);

/* Copies from a page to any address that is mapped above 0x2000. */
void page_copy(uint8_t page, uint16_t from, void *to, uint16_t n);

/* --- the interrupt: time, keys, clock --- */
extern volatile uint8_t frames;
extern volatile uint8_t key_rows[8];
extern volatile uint8_t key_down;       /* a key other than the shifts */
extern uint8_t video_60;

extern volatile uint8_t clock_on;       /* it counts */
extern volatile uint8_t clock_new;      /* clock_now changed */
extern volatile uint8_t clock_out;      /* the time is over */
extern uint8_t clock_used;
extern uint8_t clock_now[6];            /* frames, then 4 characters, seconds first */
extern uint8_t clock_limit[4];

void interrupts_on(void);

/* --- files --- */
extern char file_name[13];
uint8_t file_save(void);                /* 1: it failed */
uint8_t file_load(void);

void tick_sound(uint16_t half);         /* one period of the speaker */
void machine_reset(void);

/* --- bank rules from bank screen --- */
void far_rules(void (*fn)(void));
uint8_t far_rules_u8(uint8_t (*fn)(void));

#endif
