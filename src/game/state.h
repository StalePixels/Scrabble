/* The state of a game, and the tables that go with it.
 *
 * The original keeps both in one block of its memory, 0xADA0 to 0xBC33. The
 * block is loaded from the player's file and has the same layout here, so a
 * table is where the original has it, and a saved game is the same file.
 * docs/map.md describes each part. */
#ifndef STATE_H
#define STATE_H

#include <stdint.h>

#define V_FIRST   0xADA0
#define V_SIZE    0x0E94
extern uint8_t v[V_SIZE];
#define V(a)      v[(a) - V_FIRST]
#define VP(a)     (v + ((a) - V_FIRST))
#define VW(a)     (*(uint16_t *)VP(a))

/* --- the game */
#define PLAYERS       V(0xADA0)     /* 2 to 4 */
#define FIRST_PLAYER  V(0xADA1)
#define PASSES        V(0xADA3)     /* turns in this round without a word */
#define HIDE_THINK    V(0xADA5)     /* 0xFF: do not show the search */
#define HIDE_RACKS    V(0xADA6)
#define PLACE_SPEED   V(0xADA7)     /* 0 fast to 8 slow */
#define HUMANS        V(0xADA9)     /* both count down from 0 */
#define COMPUTERS     V(0xADAA)
#define CURRENT       V(0xADAB)

/* --- the player whose turn it is: a copy of the record */
#define PLAYER        VP(0xADAC)
#define LEVEL         V(0xADAC)     /* 0 a person, 1 to 8 a computer */
#define NAME          V(0xADAD)     /* number of the text buffer */
#define RACK_COUNT    V(0xADAE)
#define RACK          VP(0xADAF)
#define TILES_USED    V(0xADB6)     /* tiles to draw at the end of the turn */
#define SCORE_SLOT    V(0xADB7)
#define PLAYER_SIZE   12
#define RECORD(n)     VP(0xADCB + 13 * (n))

/* --- the search */
#define BLANKS_USED   V(0xADB8)
#define BLANK_AT      VP(0xADB9)    /* places in the word, 2 */
#define LIMIT         V(0xADBB)     /* words left that need not be better */
#define LENGTHS       V(0xADBC)     /* entry of the table of lengths */
#define WORK_COUNT    V(0xADBE)     /* a copy of the rack, bit 7: used */
#define WORK          VP(0xADBF)
#define USED          V(0xADC6)
#define WORD          VP(0xADFE)    /* the word to place, bit 7: a blank */
#define WORD_LEN      V(0xAE0D)
#define SLOT_MOVE     V(0xAE0E)
#define T_GOAL        VP(0xAE0F)    /* by level: a score that ends the search */
#define T_LENGTHS     VP(0xAE17)    /* by level: LENGTHS at the start */
#define ROUNDS        V(0xAE20)
#define T_LONGEST     VP(0xAE21)    /* by LENGTHS: length + 1 */
#define T_SHORTEST    VP(0xAE31)

/* --- a place on the board: 'A' across or 'D' down, row and column from 1 */
#define LINE          V(0xAE41)     /* 1 to 15 rows, 16 to 30 columns */
#define DIR           V(0xAE42)
#define ROW           V(0xAE43)
#define COL           V(0xAE44)
#define LINE_OPEN     V(0xAE45)     /* bit 7: a word can touch this line */
#define LINE_FIRST    V(0xAE46)
#define LINE_LAST     V(0xAE47)
#define LINE_CELLS    VW(0xAE48)    /* the original's address of the line */
#define NEAR_FIRST    V(0xAE4B)
#define NEAR_LAST     V(0xAE4C)
#define POS           V(0xAE4D)     /* place in the line, from 0 */
#define SAVED_DIR     V(0xAE50)
#define SAVED_ROW     V(0xAE51)
#define SAVED_COL     V(0xAE52)
#define START         V(0xAE53)
#define FOUND_LEN     V(0xAE56)
#define FLAGS         V(0xAE57)
#define NEEDED        V(0xAE58)     /* the letter that must be on the board */
#define BLANKS        V(0xAE59)     /* blanks in the rack, less 1 */
#define SLOT(n)       VW(0xAE5D + 2 * (n))
#define CURSOR_ROW    V(0xAE77)
#define CURSOR_COL    V(0xAE78)
#define T_LINES       VP(0xAE79)    /* 3 bytes for each line */
#define BOARD         VP(0xAF0F)    /* 15 rows, then 15 columns */
#define T_PREMIUMS    VP(0xB0DC)

/* --- the best move */
#define BEST_DIR      V(0xB194)
#define BEST_ROW      V(0xB195)
#define BEST_COL      V(0xB196)
#define BEST_LEN      V(0xB197)
#define BEST_BUFFER   V(0xB198)
#define SLOT_BEST     V(0xB199)
#define SLOT_RATED    V(0xB19A)
#define SLOT_RATING   V(0xB1A0)
#define SLOT_GOAL     5

/* --- the words that a move makes */
#define WORDS         V(0xB1A1)
#define BAD_WORDS     V(0xB1A2)
typedef struct {
    uint8_t buffer, bad, len;
} word_t;
#define WORD_LIST     ((word_t *)VP(0xB1A6))

/* --- letters: 'A' to 'Z', then the blank */
#define T_LETTERS     VP(0xB1CE)
#define T_VALUES      VP(0xB1E9)
#define T_BAG         VP(0xB204)
#define BAG           VP(0xB23A)
#define ON_BOARD      VP(0xB255)
#define T_BONUS       VP(0xB270)
#define T_PENALTY     VP(0xB28B)
#define BAG_COUNT     V(0xB2A6)

/* --- the dictionary: the word that is read now */
#define D_FIRST       0xB2A9
#define D_SIZE        0x2A
#define D_LEN         V(0xB2A9)
#define D_KEEP        V(0xB2AA)
#define D_NEW         V(0xB2AB)
#define D_ENDING      V(0xB2AC)
#define D_FLAGS       V(0xB2AD)
#define D_SET         V(0xB2AE)
#define D_ENDINGS     V(0xB2AF)
#define D_LEFT        V(0xB2B0)
#define D_LETTER      V(0xB2B1)
#define D_START       V(0xB2B4)
#define D_STEM        V(0xB2B5)
#define D_WORD        VP(0xB2B6)
#define D_AT          VW(0xB2C5)
#define D_SET_AT      VW(0xB2CB)
#define D_START_AT    VW(0xB2D1)
#define D_COPY        VP(0xB2D3)
#define T_INDEX(n)    VW(0xB2FD + 2 * (n))
#define T_ENDINGS(n)  VW(0xB386 + 2 * (n))
#define T_SETS(n)     VW(0xB549 + 2 * (n))

/* --- the random numbers. Waiting for a key counts seed_time. */
extern uint8_t seed_time;
extern uint16_t seed;

/* --- the text buffers of the original (0xCA2E): names 1 to 4, words from 7 */
extern uint8_t texts[256];
uint8_t *text_buffer(uint8_t n);

#endif
