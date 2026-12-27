/* The rules of the game, as docs/map.md has them. Counters of 8 bits wrap as
 * the original's do. */
#include <stdint.h>
#include <string.h>

#include "state.h"
#include "rules.h"

/* --- random numbers -------------------------------------------------------- */

uint8_t rnd(uint8_t n)
{
    seed = (uint16_t)((uint32_t)seed * (((uint16_t)seed_time << 8) | 0xFD)) + 1;
    return (uint8_t)(((uint32_t)seed * (uint16_t)(n + 1)) >> 16);
}

/* --- the start of a game --------------------------------------------------- */

void board_clear(void)
{
    uint8_t i, *p = T_LINES;
    const uint8_t *q;

    for (i = 30; i; --i) {
        *p++ = 0;
        *p++ = 16;
        *p++ = 0;
    }
    p = T_LINES + 7 * 3;                /* the row and the column of the centre */
    p[0] = p[45] = 0x80;
    p[1] = p[46] = 8;
    p[2] = p[47] = 8;
    for (p = BOARD; p != BOARD + 225; ++p)
        *p = 2;
    for (q = T_PREMIUMS; *q; q += 3)
        BOARD[(uint8_t)((q[0] - 1) * 15 + q[1] - 1)] = q[2];
    memcpy(BOARD + 225, BOARD, 225);
}

void bag_fill(void)
{
    uint8_t i, *p = RECORD(0) + 2;

    BAG_COUNT = 100;
    memcpy(BAG, T_BAG, 27);
    memset(ON_BOARD, 0, 27);
    for (i = 4; i; --i, p += 13)
        memset(p, 0, 8);
}

static uint8_t letter_index(uint8_t letter)
{
    letter &= 0x7F;
    return letter == ' ' ? 26 : (uint8_t)(letter - 'A');
}

void bag_return(uint8_t letter)
{
    ++BAG_COUNT;
    ++BAG[letter_index(letter)];
}

uint8_t bag_take(uint8_t n)
{
    uint8_t i = 27;

    do {
        --i;
        n -= BAG[i];
    } while (n && !(n & 0x80));
    --BAG[i];
    --BAG_COUNT;
    return T_LETTERS[i];
}

/* --- players and racks ----------------------------------------------------- */

void player_get(void)
{
    memcpy(PLAYER, RECORD(CURRENT), PLAYER_SIZE);
    LENGTHS = T_LENGTHS[LEVEL];
}

void player_put(void)
{
    memcpy(RECORD(CURRENT), PLAYER, PLAYER_SIZE);
}

void work_copy(void)
{
    memcpy(VP(0xADBE), VP(0xADAE), 9);
    V(0xADC7) = BLANKS_USED;
    V(0xADC8) = BLANK_AT[0];
    V(0xADC9) = BLANK_AT[1];
}

void work_unmark(void)
{
    uint8_t i, *p = WORK;

    BLANKS = 0xFF;
    for (i = WORK_COUNT; i; --i) {
        *p &= 0x7F;
        if (*p++ == ' ')
            ++BLANKS;
    }
    USED = 0;
}

uint8_t work_mark(uint8_t letter)
{
    uint8_t i, *p = WORK;

    for (i = WORK_COUNT; i; --i, ++p)
        if (*p == letter) {
            *p |= 0x80;
            ++USED;
            return 0;
        }
    return 1;
}

void rack_keep_unused(void)
{
    uint8_t i, *from = WORK, *to = RACK;

    RACK_COUNT = TILES_USED = 0;
    for (i = WORK_COUNT; i; --i, ++from)
        if (*from & 0x80)
            ++TILES_USED;
        else {
            *to++ = *from;
            ++RACK_COUNT;
        }
    while (to != RACK + 7)
        *to++ = 0;
}

/* 1: the word needs tiles that are neither on the board nor in the rack */
uint8_t tiles_missing(void)
{
    uint8_t i, c;
    const uint8_t *p = WORD;

    work_copy();
    for (i = WORD_LEN; i; --i) {
        c = *p++;
        if (c & 0x80)
            c = ' ';
        else if (ON_BOARD[letter_index(c)])
            continue;
        if (work_mark(c))
            return 1;
    }
    return 0;
}

/* --- lines of the board ---------------------------------------------------- */

void line_find(void)
{
    if (DIR == 'A') {
        POS = COL - 1;
        LINE = ROW;
    } else {
        POS = ROW - 1;
        LINE = COL + 15;
    }
    LINE_CELLS = 0xAF00 + 15 * LINE;
}

/* A word on this line can also touch the words of the lines beside it. */
void line_limits(void)
{
    const uint8_t *p;
    uint8_t n, first, last;

    line_find();
    n = LINE;
    p = T_LINES - 3 + 3 * n;
    LINE_OPEN = p[0];
    LINE_FIRST = first = p[1];
    LINE_LAST = last = p[2];
    if (n != 1 && n != 16) {
        if (first >= p[-2])
            first = p[-2];
        if (last < p[-1])
            last = p[-1];
    }
    if (n != 15 && n < 30) {
        if (first >= p[4])
            first = p[4];
        if (last < p[5])
            last = p[5];
    }
    NEAR_FIRST = first + 1;
    NEAR_LAST = last;
}

void place_restore(void)
{
    DIR = SAVED_DIR;
    ROW = SAVED_ROW;
    COL = SAVED_COL;
    line_limits();
}

static void turn(void)
{
    DIR = DIR == 'A' ? 'D' : 'A';
}

/* The next letter of the word, when DIR is the other direction. */
static void step_across(void)
{
    if (DIR == 'A')
        ++ROW;
    else
        ++COL;
}

/* 1: no cell beside or under the word has a letter or is the centre */
uint8_t word_alone(void)
{
    uint8_t *place = DIR == 'A' ? &ROW : &COL;
    uint8_t rows = 3, n, c, r = 1;
    const uint8_t *cell;

    if (--*place == 0)
        goto next;
    for (;;) {
        line_find();
        cell = &line_cell(POS);
        for (n = FLAGS & 0x80 ? D_LEN : WORD_LEN; n; --n) {
            c = *cell++;
            if (c >= 9 || c == 7) {
                r = 0;
                goto end;
            }
        }
next:
        if (--rows == 0 || ++*place >= 16)
            break;
    }
end:
    place_restore();
    return r;
}

/* --- a move ---------------------------------------------------------------- */

uint8_t move_check(void)
{
    const uint8_t *cell, *p;
    uint8_t n, c, joined = 0;

    line_limits();
    if (!(LINE_OPEN & 0x80))
        return 1;
    if (POS && line_cell(POS - 1) >= 8)
        return 1;
    n = POS + WORD_LEN;
    if (n > 15 || (n != 15 && line_cell(n) >= 8))
        return 1;
    work_copy();
    USED = 0;
    cell = &line_cell(POS);
    p = WORD;
    for (n = WORD_LEN; n; --n, ++p) {
        c = *cell++ & 0x7F;
        if (c >= 7) {
            ++joined;
            if (c != 7) {
                if (c != *p)
                    return 1;
                continue;
            }
        }
        if (work_mark(*p & 0x80 ? ' ' : *p))
            return 1;
    }
    TILES_USED = USED;
    if (!USED)
        return 1;
    return joined ? 0 : word_alone();
}

/* 1: the empty cell at POS has no letter beside it in its line. Otherwise *start
 * is the first cell of the word that goes through it. */
static uint8_t no_cross(uint8_t *start)
{
    uint8_t c = POS;

    if (!c || line_cell(c - 1) <= 8) {
        if (c == 14 || line_cell(c + 1) < 8)
            return 1;
    }
    while (c && line_cell(c - 1) > 8)
        --c;
    *start = c;
    return 0;
}

static const uint8_t *next_empty(const uint8_t *letter)
{
    for (;;) {
        line_find();
        if (line_cell(POS) < 8)
            return letter;
        ++letter;
        step_across();
    }
}

void move_words(void)
{
    word_t *w = WORD_LIST;
    const uint8_t *letter = WORD;
    uint8_t *to = text_buffer(w->buffer);
    uint8_t i, n, c, empty, len;

    WORDS = 1;
    w->len = WORD_LEN;
    for (i = WORD_LEN; i; --i)
        *to++ = *letter++ & 0x7F;
    *to = 0x0D;
    ++w;
    turn();
    letter = WORD;
    for (n = USED; n; --n) {
        letter = next_empty(letter);
        if (!no_cross(&i)) {
            to = text_buffer(w->buffer);
            for (empty = 0, len = 0; i != 15; ++i) {
                c = line_cell(i);
                if (c <= 8) {
                    if (empty)
                        break;
                    empty = 1;
                    c = *letter;
                }
                ++len;
                *to++ = c & 0x7F;
            }
            *to = 0x0D;
            w->len = len;
            ++WORDS;
            ++w;
        }
        ++letter;
        step_across();
    }
    place_restore();
}

static uint8_t value(uint8_t letter)
{
    return letter & 0x80 ? 0 : T_VALUES[letter_index(letter)];
}

static uint8_t word_times, letter_times;

static void premium(uint8_t cell)
{
    letter_times = 1;
    if (cell == 3)
        letter_times = 2;
    else if (cell == 4)
        letter_times = 3;
    else if (cell == 6)
        word_times *= 3;
    else if (cell != 2)                 /* 5, and 7 for the centre */
        word_times *= 2;
}

void move_score(void)
{
    uint16_t total = 0;
    uint8_t n, i, c, sum, empty, bonus = 0, penalty = 0;
    const uint8_t *letter = WORD, *cell;

    if (WORD_LEN >= 5)
        penalty = USED << 1;
    if (USED == 7)
        total = 50;
    line_find();
    cell = &line_cell(POS);
    word_times = 1;
    for (sum = 0, n = WORD_LEN; n; --n, ++letter) {
        c = *cell++;
        letter_times = 1;
        if (c <= 8) {
            premium(c);
            c = *letter;
        }
        sum += value(c) * letter_times;
    }
    total += sum * word_times;

    turn();
    letter = WORD;
    for (n = USED; n; --n) {
        letter = next_empty(letter);
        if (!no_cross(&i)) {
            word_times = 1;
            for (sum = 0, empty = 0; i != 15; ++i) {
                c = line_cell(i);
                letter_times = 1;
                if (c <= 8) {
                    if (empty)
                        break;
                    empty = 1;
                    premium(c);
                    c = *letter;
                }
                sum += value(c) * letter_times;
            }
            total += sum * word_times;
        }
        ++letter;
        step_across();
    }
    SLOT(SLOT_MOVE) = total;
    letter = WORK;
    for (n = WORK_COUNT; n; --n, ++letter)
        if (*letter & 0x80) {
            i = letter_index(*letter);
            bonus += T_BONUS[i];
            penalty += T_PENALTY[i];
        }
    SLOT(SLOT_RATING) = total + bonus - penalty;
    DIR = SAVED_DIR;
    ROW = SAVED_ROW;
    COL = SAVED_COL;
}

/* Puts n letters on the board of one direction. The count of a letter goes up
 * in both directions: only 0 and not 0 matter. */
static void commit(const uint8_t *letter, uint8_t n)
{
    uint8_t *cell, *p;
    uint8_t line, c, at;

    line_find();
    line = LINE;
    at = POS;
    cell = &line_cell(at);
    p = T_LINES - 3 + 3 * line;
    do {
        c = *letter++;
        if ((*cell & 0x7F) != c) {
            *cell = c;
            if (c & 0x80)
                ++ON_BOARD[26];
            ++ON_BOARD[letter_index(c)];
        }
        if (line != 1 && line != 16)
            p[-3] = 0x80;
        p[0] = 0x80;
        if (line != 15 && line != 30)
            p[3] = 0x80;
        ++at;
        if (at <= 15) {
            if (at < p[1])
                p[1] = at;
            if (at > p[2])
                p[2] = at;
        }
        ++cell;
    } while (--n);
}

void move_commit(void)
{
    const uint8_t *letter = WORD;
    uint8_t n;

    DIR = SAVED_DIR;
    ROW = SAVED_ROW;
    COL = SAVED_COL;
    commit(letter, WORD_LEN);
    turn();
    for (n = WORD_LEN; n; --n) {
        commit(letter++, 1);
        step_across();
    }
}

/* 1: slot a is less than slot b */
uint8_t slots_less(uint8_t a, uint8_t b, uint8_t *equal)
{
    uint16_t x = SLOT(a), y = SLOT(b), t;

    if (x & 0x8000) {
        t = x;
        x = y;
        y = t;
    }
    *equal = x == y;
    return x < y;
}

/* --- the dictionary --------------------------------------------------------
 *
 * A record has the letters that differ from the word before it, and the number
 * of a set of endings. */

static void dict_letter(void)
{
    ++D_LETTER;
    D_AT = T_INDEX(D_LETTER - 'A');
}

/* Reads the head of the next record. 1: the end of the dictionary. */
static uint8_t dict_record(void)
{
    const uint8_t *p;
    uint8_t c;
    uint16_t at;

    for (;;) {
        dict_map(D_LETTER >= 'P');
        at = D_AT;
        p = DICT(at);
        c = *p;
        if (c)
            break;
        ++p;
        ++at;
        c = *p;
        if (!c) {
            if (!p[1])
                return 1;
        } else if (LEVEL >= 5 || !LEVEL)
            break;                      /* the rare words of this letter */
        dict_letter();
    }
    D_FLAGS = c;
    D_NEW = (c & 0x0F) >> 1;
    D_ENDING = D_SET = D_ENDINGS = D_LEFT = 0;
    if (c & 1) {
        ++at;
        D_SET = *++p;
    }
    D_AT = at + 1;
    ++p;
    D_KEEP = c = (c >> 4) & 7;
    D_STEM = c + D_NEW;
    if (!c)
        D_LETTER = *p;
    return 0;
}

/* The next ending of the word. 1: there is none. */
uint8_t dict_next_ending(void)
{
    const uint8_t *p;
    uint8_t n;

    if (D_LEFT == 0)
        return 1;
    p = VP(D_SET_AT);
    n = p[--D_LEFT];
    p = VP(T_ENDINGS(n - 1));
    D_ENDING = n = *p++;
    D_LEN = D_STEM + n;
    memcpy(D_WORD + D_STEM, p, n);
    return 0;
}

void dict_word(void)
{
    uint8_t n = D_NEW;
    uint16_t at;

    D_LEN = D_STEM;
    dict_map(D_LETTER >= 'P');
    if (n)
        memcpy(D_WORD + D_KEEP, DICT(D_AT), n);
    if (D_SET) {
        at = T_SETS(D_SET - 1);
        D_ENDINGS = D_LEFT = V(at);
        D_SET_AT = at + 1;
        if (D_FLAGS & 0x80)
            dict_next_ending();
    }
}

void dict_restart(void)
{
    D_AT = VW(0xB2CF) = 0xC000;
    memset(VP(D_FIRST), 0, 9);
    dict_record();
    dict_word();
}

uint8_t dict_next_word(void)
{
    D_AT += D_NEW;
    if (dict_record()) {
        dict_restart();
        return 1;
    }
    return 0;
}

uint8_t dict_seek(uint8_t before)
{
    D_LETTER = before;
    dict_letter();
    return dict_record();
}

/* 1: the word is not in the dictionary */
static uint8_t word_bad(const uint8_t *text, uint8_t len)
{
    uint8_t i;

    dict_restart();
    dict_seek(text[0] - 1);
    while (D_LETTER == text[0]) {
        dict_word();
        if (len >= D_STEM)
            for (;;) {
                if (D_LEN == len) {
                    for (i = 0; i != len && text[i] == D_WORD[i]; ++i)
                        ;
                    if (i == len)
                        return 0;
                    if (i + 1 < D_STEM)
                        break;
                }
                if (dict_next_ending())
                    break;
            }
        if (dict_next_word())
            break;
    }
    return 1;
}

/* A computer's own word is from the dictionary, so its check starts at the
 * words that cross it and ends at the first bad one. */
uint8_t words_check(void)
{
    word_t *w = WORD_LIST;
    uint8_t n;

    BAD_WORDS = 0;
    memcpy(D_COPY, VP(D_FIRST), D_SIZE);
    for (n = WORDS; n; --n, ++w) {
        w->bad = 0;
        if (LEVEL && n == WORDS)
            continue;
        if (!w->buffer)
            break;
        if (word_bad(text_buffer(w->buffer), w->len)) {
            w->bad = 1;
            ++BAD_WORDS;
            if (LEVEL)
                break;
        }
    }
    memcpy(VP(D_FIRST), D_COPY, D_SIZE);
    return BAD_WORDS != 0;
}
