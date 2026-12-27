/* The course of the game: title, questions, turns, commands, end. The numbers of
 * windows, messages and prompts are the original's (docs/map.md). */
#include <stdint.h>
#include <string.h>

#include "mem/mem.h"
#include "spooge.h"
#include "../game/core.h"
#include "../game/rules.h"
#include "../game/state.h"
#include "../game/turn.h"
#include "colours.h"
#include "screen.h"
#include "win.h"

#define W_BOARD    1
#define W_RACK     2
#define W_FRAMES   3
#define W_TITLE    4
#define W_LETTERS  5
#define W_MENU     6
#define W_SIDE     7
#define W_TALK     8
#define W_RACKS    9
#define W_WHITE    10
#define W_BANNER   11
#define W_NOTICE   13
#define W_TALK_ALL 14
#define W_ALL      15
#define W_SCORES   15
#define W_EDGE     17
#define W_PREMIUMS 18
#define W_LINE     19
#define W_HELP     20
#define W_ASK      21
#define W_BOTTOM   22

/* Glyphs of the board: a letter is its character less 0x2F. */
#define G_LETTER   0x2F
#define G_BLANK    0x33                 /* a blank's letter is that much further */
#define G_WHITE    0x66
#define G_SHELF    0x32
#define G_SHELF_2  0x34
#define G_RACK     0x20                 /* of the title: an empty place in the rack */

static uint8_t cell_glyph(uint8_t c)
{
    if (c & 0x80)
        return (c & 0x7F) + G_BLANK - G_LETTER;
    return c >= 8 ? c - G_LETTER : c;
}

/* --- small things ---------------------------------------------------------- */

static void say(uint8_t n)              /* 0xA389 */
{
    message(n);
}

static void talk(uint8_t n)             /* the player's name, then a message */
{
    win_open(W_TALK);
    text_put(NAME);
    say(n);
}

static uint8_t pace;                    /* of the last delay */

static void rest(uint8_t n)             /* 0xA34E */
{
    pace = n;
    pause(4 * n);
}

static void erase_back(void)            /* 0xA398 */
{
    go_left();
    put(' ');
    go_left();
}

static void banner(uint8_t n)           /* 0x9C10 */
{
    uint8_t old = win_now;

    win_open(W_BANNER);
    put_line();
    message_centred(n);
    rest(20);
    win_clear();
    win_select(old);
}

static void score_put(uint8_t slot)     /* 0x9E6A: 4 characters */
{
    uint16_t n = SLOT(slot), d = 1000;
    uint8_t c, seen = 0;

    if (n & 0x8000)
        n = 0;
    n %= 10000;
    for (; d; d /= 10) {
        c = (uint8_t)(n / d);
        n %= d;
        if (c || d == 1)
            seen = 1;
        put(seen ? c + '0' : ' ');
    }
}

static void word_clear(void)            /* 0xA84E */
{
    uint8_t i;

    win_select(W_TALK);
    go_to(3, 1);
    for (i = 14; i; --i)
        put(' ');
    go_to(3, 1);
}

static void word_put(void)              /* the best word */
{
    uint8_t i;
    const uint8_t *p = text_buffer(BEST_BUFFER);

    word_clear();
    for (i = BEST_LEN; i && *p != 0x0D; --i)
        put(*p++ & 0x7F);
}

static void any_key(void)               /* 0xA79F */
{
    win_open(W_TALK);
    text_put(NAME);
    say(0x12);
    key_get(6);
    win_open(W_TALK);
}

/* --- the board and the racks ----------------------------------------------- */

static void line_draw(void)             /* 0xA7DE: the line of DIR, ROW, COL */
{
    uint8_t i;

    win_select(W_BOARD);
    if (DIR == 'A')
        go_to(ROW, 1);
    else
        go_to(1, COL);
    far_rules(line_find);
    for (i = 0; i != 15; ++i) {
        put_glyph(cell_glyph(line_cell(i)));
        if (DIR == 'A')
            go_right();
        else
            go_down();
    }
}

static void board_draw(void)            /* 0xA565 */
{
    uint8_t i, j;

    win_open(W_WHITE);
    go_to(1, 1);
    for (i = 15; i; --i) {
        for (j = 15; j; --j) {
            put_glyph(G_WHITE);
            go_right();
        }
        put_line();
    }
    DIR = 'A';
    COL = 1;
    for (i = 1; i != 16; ++i) {
        ROW = i;
        line_draw();
    }
}

static void rack_letters(void)          /* 0xA8B1 */
{
    uint8_t i, c;

    for (i = 0; i != RACK_COUNT; ++i) {
        c = RACK[i];
        put(win_now == W_RACKS && c == ' ' ? ',' : c);
    }
}

static void small_rack(uint8_t n)       /* 0xA104 */
{
    uint8_t mine = CURRENT, i;

    if (HIDE_RACKS & 0x80)
        return;
    win_select(W_RACKS);
    go_to(n * 4 + 1, 1);
    far_rules(work_copy);
    if (n != mine) {
        CURRENT = n;
        far_rules(player_get);
        CURRENT = mine;
    }
    rack_letters();
    for (i = 7 - RACK_COUNT; i; --i) {
        put_glyph(G_SHELF);
        go_right();
        if (!--i)
            break;
        put_glyph(G_SHELF_2);
        go_right();
    }
    RACK_COUNT = WORK_COUNT;
    memcpy(RACK, WORK, WORK_COUNT);
}

static void racks_draw(void)            /* 0xA0D1 */
{
    uint8_t i;

    if (!LEVEL || !(HIDE_RACKS & 0x80)) {
        win_select(W_RACK);
        rack_letters();
        for (i = 7 - RACK_COUNT; i; --i) {
            put_glyph(G_RACK);
            go_right();
        }
    }
    small_rack(CURRENT);
}

static void panel_draw(uint8_t n)       /* 0xA4C5: player n, from 1 */
{
    const uint8_t *p = VP(0xADCA + 13 * (n - 1));
    uint8_t row = 5 * n - 4;

    win_select(W_SCORES);
    go_to(row, 0x1B);
    say(0x1A);
    go_to(row + 1, 0x1B);
    say(0x1B);
    go_to(row, 0x22);
    text_put(n);
    at_get();
    go_to(row + 1, 0x20);
    put(p[1] ? p[1] | 0x30 : ' ');
    go_to(row + 1, 0x27);
    score_put(p[12]);
}

static void players_draw(void)          /* 0xA210 */
{
    uint8_t n;

    win_select(W_FRAMES);
    say(0x55);
    for (n = PLAYERS; n; --n)
        small_rack(n - 1);
    for (n = PLAYERS; n; --n)
        panel_draw(n);
    far_rules(player_get);
}

static void side_draw(void)             /* 0xA200 */
{
    win_select(W_EDGE);
    say(0x59);
    racks_draw();
    players_draw();
}

static void menu_draw(void)             /* 0xA37D */
{
    win_select(W_MENU);
    say(0x10);
}

static void bag_draw(void)              /* 0x9050 */
{
    win_select(W_SCORES);
    go_to(0x18, 0x1B);
    say(0x2F);
    SLOT(SLOT_MOVE) = BAG_COUNT;
    score_put(SLOT_MOVE);
    SLOT(SLOT_MOVE) = 0;
}

static void tiles_take(void)            /* 0x8FEB */
{
    uint8_t some = BAG_COUNT && TILES_USED;

    far_rules(draw_tiles);
    if (some)
        bag_draw();
}

static void word_place(void)            /* 0x9992: tile by tile */
{
    uint8_t i, c;

    win_select(W_BOARD);
    pace = PLACE_SPEED + 3;
    far_rules(place_restore);
    go_to(ROW, COL);
    for (i = 0; i != WORD_LEN; ++i) {
        c = line_cell(POS + i);
        if (c < 8)
            c = WORD[i];
        put_glyph(cell_glyph(c));
        rest(pace);
        if (DIR == 'A')
            go_right();
        else
            go_down();
    }
}

/* --- from the search ------------------------------------------------------- */

void *screen_word(void)
{
    word_put();
    score_put(SLOT_BEST);
    return 0;
}

void *screen_place(void)                /* 0xAAE0: the cursor goes to the word */
{
    win_select(W_BOARD);
    pace = PLACE_SPEED + 3;
    go_to(CURSOR_ROW, CURSOR_COL);
    cursor(1);
    while (CURSOR_ROW != SAVED_ROW) {
        CURSOR_ROW += CURSOR_ROW < SAVED_ROW ? 1 : -1;
        rest(pace);
        go_to(CURSOR_ROW, CURSOR_COL);
    }
    while (CURSOR_COL != SAVED_COL) {
        CURSOR_COL += CURSOR_COL < SAVED_COL ? 1 : -1;
        rest(pace);
        go_to(CURSOR_ROW, CURSOR_COL);
    }
    return 0;
}

static uint8_t command(uint8_t n);

/* A key during a computer's turn. 1 ends the game, 2 ends the turn. */
void *screen_poll(void)
{
    uint8_t c, r;

    if (clock_new)
        clock_draw();
    if (clock_out)
        c = 2;
    else {
        c = key_take();
        if (!c)
            return 0;
        c -= '0';
        if (c >= 6)
            return 0;
    }
    r = command(c);
    if (r == 'Y')
        return (void *)(uint16_t)c;
    talk(0x13);
    win_select(W_BOARD);
    go_to(CURSOR_ROW, CURSOR_COL);
    cursor(1);
    return 0;
}

/* --- commands -------------------------------------------------------------- */

static uint8_t sure(void)               /* 0x9FF5: 'Y', also when time is over */
{
    uint8_t c;

    do {
        if (clock_out)
            return 'Y';
        time_ends = 0;
        word_clear();
        c = ask(0x12);
    } while (c == 0x0D);
    win_clear();
    time_ends = 1;
    return c;
}

static void show_help(void)             /* 0xA896 */
{
    win_open(W_HELP);
    say(0x5A);
    any_key();
    win_open(W_HELP);
    side_draw();
}

static void show_premiums(void)         /* 0xA1B4 */
{
    uint8_t i;

    win_open(W_PREMIUMS);
    say(0x1C);
    go_to(1, 2);
    for (i = 0; i != 4; ++i) {
        go_to(1 + 3 * i, 2);
        put_glyph(V(0xB0D1 + i));
    }
    any_key();
    win_open(W_PREMIUMS);
    players_draw();
}

static void show_tiles(void)            /* 0xA876: how many there are of each */
{
    win_open(W_PREMIUMS);
    win_open(W_TITLE);
    say(0x24);
    any_key();
    win_open(W_TITLE);
    side_draw();
}

static void show_values(void)           /* 0x9DAB */
{
    win_open(W_LETTERS);
    say(0x22);
    any_key();
    win_open(W_LETTERS);
    side_draw();
    menu_draw();
}

static void file_ask(void)              /* 0x8D7D */
{
    uint8_t *p = text_buffer(16);

    win_open(W_ASK);
    cursor(1);
    memset(p, ' ', 8);
    ask_buffer = p;
    ask(0x1D);
    cursor(0);
    memcpy(file_name, p, key_index);
    memcpy(file_name + key_index, ".SRB", 5);
}

static uint8_t save_or_quit(void)       /* 0xA01E */
{
    uint8_t c, empty;

    time_ends = 0;
    for (;;) {
        word_clear();
        if (ask(0x19) != 'Y')
            break;
        clock_stop();
        win_open(W_BOTTOM);
        file_ask();
        empty = !key_index;
        empty |= file_save();
        win_clear();
        if (!empty)
            break;
        word_clear();
        say(0x51);
        rest(20);
        win_open(W_TALK_ALL);
    }
    clock_start();
    do {
        word_clear();
        c = ask(0x1A);
    } while (c == 0x0D);
    win_clear();
    win_open(W_EDGE);
    side_draw();
    time_ends = 1;
    return c;
}

static uint8_t change(void)             /* 0xA3CD */
{
    uint8_t c, i, n, most;
    uint8_t *p = WORD, *q;

    if (sure() != 'Y')
        return 0;
    time_ends = 0;
    win_clear();
    say(0x29);
    cursor(1);
    far_rules(work_copy);
    n = most = RACK_COUNT;
    for (;;) {
        c = key_get(7);
        if (c == 0x0C) {
            if (n == most)
                continue;
            --p;
            erase_back();
            for (q = WORK, i = WORK_COUNT; i; --i, ++q)
                if (*q == (*p | 0x80)) {
                    *q &= 0x7F;
                    break;
                }
            ++n;
        } else if (c == 0x0D) {
            if (n == most) {
                time_ends = 1;
                return c;
            }
            break;
        } else {
            for (q = WORK, i = n ? WORK_COUNT : 0; i && *q != c; --i, ++q)
                ;
            if (i) {
                *q |= 0x80;
                *p++ = c;
                --n;
            } else {
                error_sound();
                erase_back();
            }
        }
    }
    for (q = WORK, i = WORK_COUNT; i; --i, ++q)
        if (*q & 0x80) {
            far_value = *q & 0x7F;
            far_rules(bag_return_far);
        }
    far_rules(rack_keep_unused);
    tiles_take();
    time_ends = 1;
    return 'Y';
}

static void juggle(void)                /* 0x9C3D: the rack in another order */
{
    uint8_t n, i, *to = RACK;

    far_rules(work_copy);
    for (n = WORK_COUNT; n;) {
        far_value = WORK_COUNT;
        far_rules(rnd_far);
        i = (uint8_t)(seed >> 8) & 7;
        if (i > WORK_COUNT)
            continue;
        if (i)
            --i;
        if (WORK[i]) {
            *to++ = WORK[i];
            WORK[i] = 0;
            --n;
        }
    }
}

static void hint(void)                  /* 0x9B85: a search at level 8 */
{
    uint8_t hide = HIDE_THINK, old = FLAGS & 0x80;

    win_open(W_BANNER);
    win_open(W_TALK_ALL);
    say(0x31);
    far_rules(work_copy);
    HIDE_THINK = 0;
    LEVEL = 8;
    far_rules(search_begin);
    FLAGS |= old;
    far_rules_u8(search);
    if (BEST_LEN)
        rest(14);
    else
        banner(0x49);
    HIDE_THINK = hide;
    LEVEL = 0;
}

static uint8_t command(uint8_t n)
{
    switch (n) {
    case 0: show_help(); break;
    case 1: return save_or_quit();
    case 2: return sure();
    case 3: show_premiums(); break;
    case 4: show_tiles(); break;
    case 5: show_values(); break;
    case 6: return change();
    case 7: juggle(); break;
    case 8: hint(); break;
    }
    return 0;
}

/* --- a person's turn ------------------------------------------------------- */

#define R_WORD 0xFF

/* 0x9EEC: the word, in WORD. Returns R_WORD, or the number of a command. */
static uint8_t word_read(void)
{
    uint8_t c, n = 0;

    cursor(1);
    BLANKS_USED = 0;
    WORD_LEN = 0;
    for (;;) {
        time_ends = n == 0;
        if (n && clock_out)
            c = 0x0C;
        else
            c = key_get(7);
        if (!n) {
            if (c == 0x0D || c == 0x0C)
                continue;
            if (c >= '0' && c <= '9') {
                cursor(0);
                time_ends = 1;
                return c - '0';
            }
        }
        if (c == 0x0D) {
            if (n == 1)
                continue;
            break;
        }
        if (c == 0x0C) {                /* a blank has a mark in the line below */
            go_left();
            put(' ');
            go_down();
            go_left();
            put(' ');
            go_left();
            go_up();
            --n;
            if (WORD[n] & 0x80)
                --BLANKS_USED;
            continue;
        }
        if (key_index >= 0x1C) {
            erase_back();
            continue;
        }
        if (c == ' ') {                 /* a blank, then the letter that it is */
            if (BLANKS_USED >= 2) {
                erase_back();
                continue;
            }
            go_left();
            go_down();
            put('/');
            go_up();
            go_left();
            for (;;) {
                c = key_get(7);
                if (c == 0x0C)
                    continue;
                if (key_index < 0x1B)
                    break;
                erase_back();
            }
            c |= 0x80;
            ++BLANKS_USED;
        }
        WORD[n++] = c;
        if (n == 15)
            break;
    }
    WORD_LEN = n;
    cursor(0);
    time_ends = 1;
    return R_WORD;
}

static uint8_t place_read(void)         /* 0xA5E5: 'A', 'D' or 'X' */
{
    uint8_t c;

    win_open(W_BANNER);
    say(0x46);
    win_select(W_BOARD);
    cursor(1);
    c = key_place(5);
    at_get();
    cursor(0);
    if (c != 'X') {
        DIR = SAVED_DIR = c;
        ROW = SAVED_ROW = at_row;
        COL = SAVED_COL = at_column;
    }
    win_open(W_BANNER);
    return c;
}

static void praise(void)                /* 0x9A9B */
{
    uint8_t n;

    if (USED == 7)
        n = 0x2A;
    else {
        far_value = 80;
        far_rules(rnd_far);
        if (far_value < 40)
            return;
        n = V(0xAE5D + 2 * SLOT_MOVE);
        n = n >= 20 ? 0x2B : n >= 15 ? 0x2C : n >= 10 ? 0x2D : 0x2E;
    }
    banner(n);
}

static void turn_clear(void)            /* 0x8FC9 */
{
    USED = TILES_USED = 0;
    SLOT(SLOT_MOVE) = SLOT(SLOT_BEST) = 0;
}

static void turn_keep(void)             /* 0x8FE1 */
{
    far_rules(rack_keep_unused);
    far_rules(move_commit);
}

static uint8_t person(void)             /* 0x8E48. 1: the end of the game */
{
    uint8_t c, i, fresh = 1;
    word_t *w;

    ROUNDS = 1;
    far_rules(search_begin);
    for (;;) {
        if (fresh)
            talk(0x0E);
        fresh = 1;
        racks_draw();
        word_clear();
        clock_start();
        c = word_read();
        if (c != R_WORD) {
            i = command(c);
            if (i == 'Y') {
                if (c == 1)
                    return 1;
                ++PASSES;
                turn_clear();
                return 0;
            }
            fresh = c != 7;
            continue;
        }
        if (far_rules_u8(tiles_missing)) {
            banner(0x28);
            continue;
        }
        if (place_read() == 'X')
            continue;
        if (far_rules_u8(move_check)) {
            banner(0x26);
            continue;
        }
        word_place();
        far_rules(move_words);
        far_rules_u8(words_check);
        far_rules(move_score);
        talk(0x44);
        score_put(SLOT_MOVE);
        go_to(3, 1);
        if (ask(0x11) != 'Y')
            break;
        line_draw();
    }
    for (w = WORD_LIST, i = WORDS; i; --i, ++w)
        if (w->bad) {
            win_clear();
            time_ends = 0;
            say(0x30);
            text_put(w->buffer);
            c = sure();
            time_ends = 1;
            if (c != 'Y') {
                line_draw();
                turn_clear();
                return 0;
            }
        }
    praise();
    turn_keep();
    return 0;
}

/* --- a computer's turn ----------------------------------------------------- */

static uint8_t computer(void)           /* 0x8F1C. 1: the end of the game */
{
    talk(0x13);
    if (!(HIDE_RACKS & 0x80))
        racks_draw();
    clock_start();
    if (far_rules_u8(computer_search))
        return 1;
    if (!BEST_LEN) {
        if (far_rules_u8(tiles_change)) {
            bag_draw();
            banner(0x47);
        } else
            banner(0x49);
        ++PASSES;
        turn_clear();
        return 0;
    }
    far_rules(computer_move);
    word_put();
    say(0x48);
    score_put(SLOT_BEST);
    word_place();
    turn_keep();
    return 0;
}

/* --- the game -------------------------------------------------------------- */

static uint8_t turn_play(void)          /* 0x8DE7 */
{
    uint8_t r;

    far_rules(player_get);
    if (!LEVEL) {
        if (HIDE_RACKS & 0x80)
            any_key();
        r = person();
    } else
        r = computer();
    clock_stop();
    if (r)
        return 1;
    SLOT(SCORE_SLOT) += SLOT(LEVEL ? SLOT_BEST : SLOT_MOVE);
    panel_draw(CURRENT + 1);
    tiles_take();
    if (!LEVEL || !(HIDE_RACKS & 0x80)) {
        racks_draw();
        if (HIDE_RACKS & 0x80)
            any_key();
    }
    far_rules(player_put);
    if (HIDE_RACKS & 0x80) {
        win_select(W_RACK);
        go_to(1, 1);
        say(0x5F);
    }
    return 0;
}

/* 0xAB46: what is left in the racks counts against its owner and for the player
 * who has none. */
static void game_over(void)
{
    uint8_t n, i, out = 0xFF, tie, best;
    uint16_t left, all = 0;

    win_open(W_BOTTOM);
    win_open(W_RACK);
    win_open(W_TALK);
    win_open(W_BANNER);
    win_open(W_ASK);
    for (n = 0; n != PLAYERS; ++n) {
        CURRENT = n;
        far_rules(player_get);
        win_select(W_ASK);
        go_to(n + 1, 1);
        text_put(NAME);
        at_get();
        go_to(at_row, 10);
        if (RACK_COUNT) {
            for (left = 0, i = 0; i != RACK_COUNT; ++i) {
                put(RACK[i]);
                left += T_VALUES[RACK[i] == ' ' ? 26 : (uint8_t)(RACK[i] - 'A')];
            }
            at_get();
            go_to(at_row, 0x15);
            put('-');
            SLOT(SLOT_RATING) = left;
            score_put(SLOT_RATING);
            SLOT(SCORE_SLOT) -= left;
            all += left;
        } else {
            at_get();
            CURSOR_ROW = at_row;
            CURSOR_COL = 0x15;
            out = n;
        }
        panel_draw(n + 1);
    }
    if (out != 0xFF) {
        CURRENT = out;
        far_rules(player_get);
        win_select(W_ASK);
        go_to(CURSOR_ROW, CURSOR_COL);
        put('+');
        SLOT(SLOT_BEST) = all;
        score_put(SLOT_BEST);
        SLOT(SCORE_SLOT) += all;
        panel_draw(out + 1);
    }
    best = PLAYERS;
    tie = 0;
    for (i = PLAYERS - 1; i; --i) {
        slot_a = best;
        slot_b = i;
        n = far_rules_u8(slots_order);
        if (n == 0)
            tie = 1;
        else if (n == 2) {
            tie = 0;
            best = i;
        }
    }
    rest(31);
    win_open(W_BANNER);
    go_to(6, 1);
    if (tie)
        say(0x15);
    else {
        text_put(best);
        say(0x0F);
    }
    error_sound();
    rest(31);
    win_clear();
}

/* 0x8C69. `turns` is what is left of the first round. */
static void game_play(uint8_t turns)
{
    for (;;) {
        for (; turns; --turns) {
            if (turn_play())
                return;
            patience = 0x13;
            if (!RECORD(CURRENT)[2]) {
                game_over();
                rest(12);
                return;
            }
            if (++CURRENT == PLAYERS)
                CURRENT = 0;
        }
        if (!BAG_COUNT && PASSES == PLAYERS) {
            game_over();
            rest(12);
            return;
        }
        CURRENT = FIRST_PLAYER;
        PASSES = 0;
        turns = PLAYERS;
    }
}

static void game_new(void)              /* 0x8BC1 */
{
    uint8_t i;

    far_rules(bag_fill);
    do {
        far_value = PLAYERS;
        far_rules(rnd_far);
    } while (far_value >= PLAYERS);
    CURRENT = FIRST_PLAYER = far_value;
    win_open(W_ASK);
    text_put(CURRENT + 1);
    say(0x33);
    rest(pace);
    win_clear();
    win_open(W_LETTERS);
    menu_draw();
    for (i = PLAYERS; i; --i) {
        far_rules(player_get);
        TILES_USED = 7;
        tiles_take();
        far_rules(player_put);
        CURRENT = CURRENT ? CURRENT - 1 : PLAYERS - 1;
    }
    win_open(W_EDGE);
    side_draw();
    far_rules(dict_restart);
    D_START_AT = D_AT;
    CURRENT = FIRST_PLAYER;
    PASSES = 0;
    patience = 0xF6;
    game_play(PLAYERS);
}

static uint8_t game_resume(void)        /* 0x8A24. 1: a game was played */
{
    uint8_t c, n;

    for (;;) {
        win_open(W_ASK);
        c = ask(0x1B);
        if (c == 'N')
            return 0;
        if (c != 'Y')
            continue;
        win_clear();
        file_ask();
        if (key_index && !file_load())
            break;
        word_clear();
        win_open(W_ASK);
        say(0x54);
        rest(14);
    }
    win_clear();
    far_rules(player_get);
    board_draw();
    side_draw();
    bag_draw();
    menu_draw();
    patience = 0x0D;
    n = PLAYERS - CURRENT + FIRST_PLAYER;
    game_play(n);
    return 1;
}

static void names_ask(void)             /* 0x9D0A */
{
    uint8_t n = 0, c, *p;

    PLAYERS = HUMANS = COMPUTERS = 0;
    for (;;) {
        win_open(W_ASK);
        if (n == 4)
            break;
        cursor(1);
        p = VP(0xADCA + 13 * n);
        ask_buffer = text_buffer(p[2]);
        ask(p[2]);
        c = key_index;
        if (!c) {
            if (n >= 2)
                break;
            cursor(0);
            win_clear();
            banner(0x4A);
            rest(28);
            continue;
        }
        ask_buffer[c] = 0x0D;
        c = ask(5);
        if (c == '0' || c == 0x0D)
            --HUMANS;
        else
            --COMPUTERS;
        p[1] = key_index ? key_index - 1 : 0;
        SLOT(p[12]) = 0;
        PLAYERS = ++n;
    }
    cursor(0);
}

static void questions(void)             /* 0x8B5E */
{
    uint8_t i, c;

    names_ask();
    pace = 10;
    for (i = 0; i != 3; ++i) {
        win_clear();
        c = ask(0x0B + i);
        if (c == 0x0D) {
            c = i == 2 ? '3' : 'Y';
            put(c);
        }
        rest(pace);
        (&HIDE_THINK)[i] = i == 2 ? c - '0' : c == 'Y' ? 0 : 0xFF;
    }
    win_clear();
}

static void digits_ask(uint8_t *to)  /* 0x8D44 */
{
    uint8_t c;

    for (;;) {
        do
            c = key_get(9);
        while (c == 0x0D);
        to[1] = c;
        do
            c = key_get(10);
        while (c == 0x0D);
        if (c != 0x0C)
            break;
        erase_back();
    }
    to[0] = c;
}

static void clock_ask(void)             /* 0x8CC7 */
{
    clock_used = 0;
    win_clear();
    if (ask(0x1C) == 'Y') {
        clock_used = 1;
        do {
            win_open(W_ASK);
            cursor(1);
            say(0x5C);
            digits_ask(clock_limit + 2);
            say(0x5D);
            digits_ask(clock_limit);
        } while (clock_limit[2] == '0' && clock_limit[3] == '0' && clock_limit[1] == '0');
        memset(clock_now + 1, '0', 4);
    }
    cursor(0);
}

/* A word of large tiles, letter by letter: cells of the window, two bytes that
 * are 0, and the message. */
static void title_word(const uint8_t *p)
{
    uint8_t n = p[7], i, last = message_length(n);

    win_title(p);
    for (i = 1; i <= last; ++i) {
        put(message_at(n, i));
        rest(8);
    }
    rest(8);
}

/* 0x9B1B and 0xA355 */
static void title(void)
{
    win_open(W_ALL);
    go_to(1, 4);
    say(0x3A);
    title_word(VP(0xB353));
    title_word(VP(0xB35B));
    win_open(W_NOTICE);
    message_centred(0x36);
    rest(28);
    win_open(W_NOTICE);
    message_centred(0x38);
    rest(28);
    win_open(W_ALL);
}

void *screen_run(void)
{
    uint8_t c, again = 0;

    seed = 0x0175;
    win_begin();
    wait_or_key(200);                   /* the loading screen */
    rect_fill(0, 0, 0, 192, C_PAPER);
    colours_begin();
    title();
    far_rules(board_clear);
    board_draw();
    for (;;) {
        if (!again) {
            if (!game_resume()) {
                questions();
                clock_ask();
                win_clear();
                game_new();
            }
        } else
            game_new();
        do {
            win_open(W_TALK_ALL);
            win_open(W_BOTTOM);
            win_open(W_ASK);
            c = ask(0x14);
        } while (c != 'Y' && c != 'N');
        if (c == 'N')
            break;
        win_open(W_ALL);
        far_rules(board_clear);
        board_draw();
        win_open(W_LETTERS);
        win_open(W_LINE);
        win_open(W_EDGE);
        win_open(W_RACK);
        do {
            win_open(W_TALK_ALL);
            c = ask(0x15);
        } while (c != 'Y' && c != 'N');
        again = c == 'Y';
        if (again)
            for (c = 0; c != PLAYERS; ++c)
                SLOT(V(0xADD6 + 13 * c)) = 0;
    }
    win_clear();
    banner(0x40);
    return 0;
}
