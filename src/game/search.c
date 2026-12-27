/* How a computer finds its move: it goes through the dictionary from where its
 * last search ended, tries each word that its letters and one letter of the
 * board can make at each place, and keeps the best. */
#include <stdint.h>
#include <string.h>

#include "state.h"
#include "rules.h"

#define F_ENDINGS  0x80         /* the word has more endings */
#define F_LINES    0x40         /* the lines have begun */
#define F_STARTS   0x20         /* the starts in this line have begun */
#define F_TRIED    0x10         /* START was tried */
#define F_FOUND    0x08

/* 1: no word with this first letter is possible */
static uint8_t letter_useless(uint8_t letter)
{
    uint8_t i;
    const uint8_t *p = WORK;

    if (letter != ' ' && ON_BOARD[(uint8_t)(letter - 'A')])
        return 0;
    for (i = WORK_COUNT; i; --i)
        if ((*p++ & 0x7F) == letter)
            return 0;
    return 1;
}

/* Sets START to put the needed letter of the word on one of the line. 1: the
 * line does not have it. */
static uint8_t start_at_needed(void)
{
    uint8_t i, c = D_WORD[NEEDED];

    for (i = LINE_FIRST - 1;;) {
        if ((line_cell(i) & 0x7F) == c && i >= NEEDED) {
            START = i - NEEDED;
            return 0;
        }
        if (++i >= LINE_LAST)
            return 1;
    }
}

/* 1: the word does not fit at START. *skip is how much further START can go. */
static uint8_t misfit(uint8_t *skip)
{
    const uint8_t *cell = &line_cell(START), *p = D_WORD;
    uint8_t n = D_LEN, i, c;

    *skip = 0;
    BLANKS_USED = 0;
    if (START && cell[-1] >= 8)
        return 1;
    for (i = 0; i != n; ++i, ++p) {
        c = *cell++;
        if (c > 8) {
            if (!((c ^ *p) & 0x7F))
                continue;
            while (i--) {
                --p;
                if (!((c ^ *p) & 0x7F))
                    break;
                ++*skip;
            }
            return 1;
        }
        if (!(*p & 0x80) && (BLANKS & 0x80))
            return 1;
    }
    work_unmark();
    cell = &line_cell(START);
    p = D_WORD;
    for (i = 0; i != n; ++i, ++p) {
        if (*cell++ >= 8 || !work_mark(*p & 0x7F))
            continue;
        if ((BLANKS & 0x80) || work_mark(' '))
            return 1;
        --BLANKS;
        BLANK_AT[BLANKS_USED ? 1 : 0] = i;
        ++BLANKS_USED;
    }
    return 0;
}

#define PLACED  0
#define ENDED   1               /* and 2, from search_poll */
#define NOWHERE 0xFF

/* The next place for the word. FLAGS says where the last call stopped. */
static uint8_t next_place(void)
{
    uint8_t c, a, skip;

    if ((a = search_poll()) != 0)
        return a;
    c = FLAGS;
    place_restore();
    if (!(c & F_LINES)) {
        a = 'A';
direction:
        c = (c | F_LINES) & ~(F_STARTS | F_TRIED);
        DIR = SAVED_DIR = a;
        ROW = COL = SAVED_ROW = SAVED_COL = 1;
    }
    for (;;) {
        if (!(c & F_STARTS)) {
            line_limits();
            if (!(LINE_OPEN & 0x80))
                goto line;
            if (NEEDED & 0x80) {
                a = NEAR_FIRST - D_LEN;
                START = (a && !(a & 0x80)) ? a - 1 : 0;
            } else if (!LINE_LAST || start_at_needed())
                goto line;
            c |= F_STARTS;
        }
        if (c & F_TRIED)
            ++START;
        c |= F_TRIED;
        for (;;) {
            if (START >= NEAR_LAST)
                break;
            a = START + D_LEN;
            if (a > 15)
                break;
            if (a != 15 && line_cell(a) >= 8) {
                ++START;
                continue;
            }
            if (!misfit(&skip)) {
                c |= F_FOUND;
                if (DIR == 'A')
                    COL = START + 1;
                else
                    ROW = START + 1;
                SAVED_DIR = DIR;
                SAVED_ROW = ROW;
                SAVED_COL = COL;
                FLAGS = c;
                return PLACED;
            }
            START += skip;
            a = START + 1;
            if (a >= NEAR_LAST || a >= 14)
                break;
            START = a;
            if (!(NEEDED & 0x80) && a >= LINE_LAST)
                break;
        }
        c &= ~(F_STARTS | F_TRIED);
line:
        a = LINE;
        if (a >= 30) {
            FLAGS = c & ~F_LINES;
            return NOWHERE;
        }
        if (a < 15) {
            ++ROW;
            ++SAVED_ROW;
        } else if (a == 15) {
            a = 'D';
            goto direction;
        } else {
            ++COL;
            ++SAVED_COL;
        }
    }
}

/* Marks with bit 7 the letters of the word that the rack has. 1: the word needs
 * a letter that is not in the rack and not on the board, or too many. */
static uint8_t word_useless(void)
{
    uint8_t i, n, *p = D_WORD;

    work_unmark();
    NEEDED = 0xFF;
    for (i = 0; i != D_LEN; ++i, ++p) {
        *p &= 0x7F;
        if (!work_mark(*p) || !work_mark(' '))
            *p |= 0x80;
        else {
            if (!ON_BOARD[(uint8_t)(*p - 'A')])
                return 1;
            NEEDED = i;
        }
    }
    n = USED;
    if (LEVEL >= 3)
        ++n;
    if (BLANKS & 0x80)
        ++n;
    return D_LEN > n;
}

/* Finds the next move that fits. WORD_LEN is 0 when the search is at its end.
 * 1: the game ends. */
static uint8_t next_move(void)
{
    uint8_t a, i, *p;

    if (FLAGS & F_STARTS)
        goto places;
    for (;;) {
        work_unmark();
        if (!(FLAGS & F_ENDINGS)) {
            dict_next_word();
            for (;;) {
                FLAGS &= ~F_FOUND;
                if (D_AT == D_START_AT && D_LETTER == D_START) {
                    --LENGTHS;
                    if (--ROUNDS & 0x80) {
                        ROUNDS = 1;
                        WORD_LEN = 0;
                        return 0;
                    }
                }
                if (!(BLANKS & 0x80) || !letter_useless(D_LETTER))
                    break;
                if (dict_seek(D_LETTER))
                    dict_restart();
                work_unmark();
            }
            FLAGS |= F_ENDINGS;
            dict_word();
            if (D_LEN >= T_LONGEST[LENGTHS]) {
                FLAGS &= ~F_ENDINGS;
                continue;
            }
            a = 0;
        } else
            a = dict_next_ending();
        while (!a && (D_LEN >= T_LONGEST[LENGTHS] || D_LEN < T_SHORTEST[LENGTHS]))
            a = dict_next_ending();
        if (a) {
            FLAGS &= ~F_ENDINGS;
            continue;
        }
        if (word_useless())
            continue;
places:
        for (;;) {
            work_unmark();
            a = next_place();
            if (a == NOWHERE)
                break;
            if (a == ENDED)
                return 1;
            if (a) {
                WORD_LEN = 0;
                return 0;
            }
            if (!USED || (D_LEN == USED && word_alone()))
                continue;
            FOUND_LEN = WORD_LEN = D_LEN;
            p = WORD;
            for (i = 0; i != D_LEN; ++i)
                *p++ = D_WORD[i] & 0x7F;
            if (BLANKS_USED) {
                WORD[BLANK_AT[0]] |= 0x80;
                if (BLANKS_USED != 1)
                    WORD[BLANK_AT[1]] |= 0x80;
            }
            return 0;
        }
    }
}

/* 1: the move is not better than the best one */
static uint8_t not_better(void)
{
    uint8_t equal, i;
    uint8_t *to;

    if (slots_less(SLOT_RATING, SLOT_RATED, &equal) || equal)
        return 1;
    SLOT(SLOT_RATED) = SLOT(SLOT_RATING);
    SLOT(SLOT_BEST) = SLOT(SLOT_MOVE);
    BEST_DIR = SAVED_DIR;
    BEST_ROW = SAVED_ROW;
    BEST_COL = SAVED_COL;
    BEST_LEN = i = WORD_LEN;
    to = text_buffer(BEST_BUFFER);
    memcpy(to, WORD, i);
    to[i] = 0x0D;
    return 0;
}

void search_begin(void)
{
    FLAGS = 0;
    BEST_LEN = 0;
    SLOT(SLOT_GOAL) = 0;
}

uint8_t search(void)
{
    uint8_t equal;

    CURSOR_ROW = CURSOR_COL = SAVED_ROW = SAVED_COL = 1;
    search_show_place();
    SLOT(SLOT_RATED) = 0;
    SLOT(SLOT_BEST) = 0;
    D_START_AT = D_AT;
    D_START = D_LETTER;
    for (;;) {
        if (next_move())
            return 1;
        if (!WORD_LEN)
            return 0;
        move_words();
        if (words_check())
            continue;
        move_score();
        if (not_better()) {
            if (--LIMIT)
                continue;
            return 0;
        }
        patience -= 2;
        LIMIT = LEVEL + patience;
        if (!(HIDE_THINK & 0x80)) {
            search_show_word();
            search_show_place();
        }
        if (!slots_less(SLOT_RATED, SLOT_GOAL, &equal))
            return 0;
    }
}
