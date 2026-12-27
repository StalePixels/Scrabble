#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "sprite/sprite.h"
#include "spooge.h"
#include "../game/core.h"
#include "../game/state.h"
#include "colours.h"
#include "screen.h"
#include "win.h"

/* The original's windows, maps, prompts, filters and messages, 0xC8D8 to
 * 0xD5DF, with the letters of the texts between them. */
static uint8_t tables[LEN_TEXTS];
#define T(a)       (tables + ((a) - 0xC8D8))
#define WINDOW(n)  T(0xC8DE + 11 * ((n) - 1))
#define PROMPT(n)  T(0xCB25 + 6 * ((n) - 1))
#define FILTER(n)  T(0xCBDF + 6 * ((n) - 1))

/* A message: its length, then its characters. Keep the address in a variable: with
 * the lookup in one expression, zsdcc can drop the high byte of the pointer. */
static const uint8_t *message_find(uint8_t n)
{
    uint16_t a = *(uint16_t *)T(0xCC21 + 2 * (n - 1));

    return T(a);
}

uint8_t win_now;
static const uint8_t *map;              /* characters to glyphs, or 0 */
static uint8_t font, w, h;              /* and the size of a cell */
#define CLICK_HALF 30                   /* of the speaker, in loops */
#define ERROR_HALF 20
static uint8_t left, top, right, bottom;        /* pixels: first and last cell */
static uint8_t x, y;
static uint8_t cursor_glyph, cursor_on;

/* --- the cursor: sprite 0, with a pattern for each glyph ------------------- */

static void cursor_pattern(uint8_t n, uint8_t f, uint8_t glyph)
{
    memset(pattern, PIC_TRANSPARENT, 256);
    glyph_copy(f, glyph, pattern, 16);
    sp_spr_8bpp_pattern_upload(n, 1, pattern);
}

static void cursor_show(void)
{
    if (cursor_on)
        sp_spr_attr4_set(0, x + 32, y + 32, cursor_glyph, SP_SPR_VISIBLE);
    else
        sp_spr_hide(0);
}

void cursor(uint8_t on)
{
    cursor_on = on;
    cursor_show();
}

/* --- windows --------------------------------------------------------------- */

void win_begin(void)
{
    page_copy(DAT_PAGE(DATA_GLYPHS, DAT_TEXTS), DAT_OFS(DAT_TEXTS), tables, LEN_TEXTS);
    memcpy(texts, T(TEXTS_FIRST), 241);
    sp_spr_hide_all(0, 0);
    cursor_pattern(0, FONT_BOARD, 8);
    cursor_pattern(1, FONT_TEXT, 8);
}

void win_select(uint8_t n)
{
    const uint8_t *p = WINDOW(n);

    win_now = n;
    cursor(0);
    map = p[0] == 5 ? T(0xC9D0) : p[0] == 0x11 ? T(0xD599) : 0;
    font = p[1] == 2 ? FONT_BOARD : p[1] == 1 ? FONT_TITLE : FONT_TEXT;
    w = fonts[font].width;
    h = fonts[font].height;
    top = (p[4] - 1) * h + p[8];
    left = (p[5] - 1) * w + p[9];
    bottom = (p[6] - 1) * h + p[8];
    right = (p[7] - 1) * w + p[9];
    cursor_glyph = font == FONT_BOARD ? 0 : 1;
    x = left;
    y = top;
}

/* A window of title letters: first and last row and column. */
void win_title(const uint8_t *p)
{
    win_select(4);
    top = (p[0] - 1) * h;
    left = (p[1] - 1) * w;
    bottom = (p[2] - 1) * h;
    right = (p[3] - 1) * w;
    x = left;
    y = top;
}

void win_clear(void)
{
    rect_fill(left, top, right - left + w, bottom - top + h, C_PAPER);
    x = left;
    y = top;
    cursor_show();
}

void win_open(uint8_t n)
{
    win_select(n);
    win_clear();
}

uint8_t at_row, at_column;

void go_to(uint8_t row, uint8_t column)
{
    uint16_t px = left + (uint16_t)(uint8_t)(column - 1) * w, py = top + (uint16_t)(uint8_t)(row - 1) * h;

    if (px <= right && py <= bottom) {
        x = px;
        y = py;
        cursor_show();
    }
}

void at_get(void)
{
    at_row = (uint8_t)(y - top) / h + 1;
    at_column = (uint8_t)(x - left) / w + 1;
}

void go_left(void)  { at_get(); go_to(at_row, at_column - 1); }
void go_right(void) { at_get(); go_to(at_row, at_column + 1); }
void go_up(void)    { at_get(); go_to(at_row - 1, at_column); }
void go_down(void)  { at_get(); go_to(at_row + 1, at_column); }

/* --- texts ----------------------------------------------------------------- */

void put_glyph(uint8_t n)
{
    glyph_draw(font, n, x, y);
}

/* A new line after the last goes to the first. */
void put_line(void)
{
    x = left;
    y = y + h > bottom ? top : y + h;
    cursor_show();
}

static void put_mapped(uint8_t c)
{
    if (map) {
        c -= map[6];
        if (c < map[4])
            c = map[7 + c];
    }
    put_glyph(c);
}

void put(uint8_t c)
{
    if (c == 0x0D) {
        put_line();
        return;
    }
    put_mapped(c);
    if (x < right)
        x += w;
    else
        put_line();
    cursor_show();
}

static void put_text(const uint8_t *p, uint8_t n)
{
    uint8_t was = cursor_on;

    cursor(0);
    for (; n; --n)
        put(*p++);
    cursor(was);
}

uint8_t message_length(uint8_t n)
{
    const uint8_t *p = message_find(n);

    return *p;
}

uint8_t message_at(uint8_t n, uint8_t i)
{
    const uint8_t *p = message_find(n);

    return p[i];
}

void message(uint8_t n)
{
    const uint8_t *p = message_find(n);

    put_text(p + 1, *p);
}

static uint8_t text_length(const uint8_t *p)
{
    uint8_t n = 0;

    while (p[n] != 0x0D)
        ++n;
    return n;
}

void text_put(uint8_t n)
{
    const uint8_t *p = text_buffer(n);

    put_text(p, text_length(p));
}

/* Each line in the middle of the window, with room for `extra` characters after
 * it. *end is where the last character starts. */
static void put_centred(const uint8_t *p, uint8_t n, uint8_t extra, uint8_t *end)
{
    uint8_t most = (uint8_t)(right - left) / w + 1, i, k;

    x = left;
    while (n) {
        for (i = 0; i != n && i != most && p[i] != 0x0D; ++i)
            ;
        rect_fill(left, y, right - left + w, h, C_PAPER);
        if (i) {
            x = left + (uint8_t)((right - left + w - (i + extra) * w) >> 1);
            for (k = 0; k != i; ++k) {
                put_mapped(p[k]);
                *end = x;
                x += w;
            }
        }
        p += i;
        n -= i;
        if (n && *p == 0x0D) {
            ++p;
            --n;
        }
        put_line();
    }
}

void message_centred(uint8_t n)
{
    const uint8_t *p = message_find(n);
    uint8_t end;

    cursor(0);
    put_centred(p + 1, *p, 0, &end);
}

/* --- time ------------------------------------------------------------------ */

static uint32_t waited;

/* The original counts n*n*n*21 T-states at 3.5469 MHz. */
void pause(uint8_t n)
{
    uint32_t frame = video_60 ? 59115UL : 70938UL;
    uint8_t now;

    waited += (uint32_t)((uint16_t)n * n) * n * 21;
    while (waited >= frame) {
        waited -= frame;
        now = frames;
        while (now == frames)
            ;
        if (clock_new)
            clock_draw();
    }
}

void wait_or_key(uint8_t n)
{
    uint8_t now;

    for (; n && !key_down; --n) {
        now = frames;
        while (now == frames)
            ;
    }
}

static void frames_wait(uint8_t n)
{
    uint8_t now;

    for (; n; --n) {
        now = frames;
        while (now == frames)
            ;
    }
}

void clock_draw(void)
{
    uint8_t i, px = 8;

    clock_new = 0;
    for (i = 5; i; --i) {
        /* minutes, a colon, seconds */
        glyph_draw(FONT_TEXT, T(0xC9D0)[7 + (i == 3 ? ':' : clock_now[i > 3 ? i - 1 : i]) - ' '], px, 184);
        px += 6;
    }
}

void clock_start(void)
{
    if (clock_used) {
        clock_now[0] = video_60 ? 60 : 50;
        clock_on = 1;
        clock_draw();
    }
}

void clock_stop(void)
{
    if (clock_used) {
        clock_on = clock_out = 0;
        clock_now[0] = 50;
        memset(clock_now + 1, '0', 4);
    }
}

/* --- keys ------------------------------------------------------------------ */

uint8_t key_index, key_echo = 1, key_click = 1, time_ends = 1;
static uint8_t key_last, key_since, key_slow, inks = 7, papers;

static const uint8_t KEYS[40] = {
    0, 'Z', 'X', 'C', 'V', 'A', 'S', 'D', 'F', 'G', 'Q', 'W', 'E', 'R', 'T', '1', '2', '3', '4', '5',
    '0', '9', '8', '7', '6', 'P', 'O', 'I', 'U', 'Y', 0x0D, 'L', 'K', 'J', 'H', ' ', 0, 'M', 'N', 'B'
};
/* With CAPS SHIFT, 0 deletes and 5 to 8 are the cursor keys. */
static const uint8_t CAPS[10] = { 0x0C, 0, 1, 2, 3, 0x08, 0x0A, 0x0B, 0x09, 4 };

static uint8_t key_scan(void)
{
    uint8_t i, bit, bits, c;
    const uint8_t *key = KEYS;

    if (!key_down)
        return 0;
    for (i = 0; i != 8; ++i) {
        bits = key_rows[i];
        for (bit = 0; bit != 5; ++bit, bits >>= 1) {
            c = *key++;
            if ((bits & 1) && c) {
                if ((key_rows[0] & 1) && c >= '0' && c <= '9') {
                    key = CAPS;
                    c = key[(uint8_t)(c - '0')];
                }
                return c;
            }
        }
    }
    return 0;
}

/* CAPS SHIFT with 3 and 4 changes the colours of the texts and the paper. */
static uint8_t key_colours(uint8_t c)
{
    if (c == 2)
        inks = (inks + 1) & 7;
    else if (c == 3)
        papers = (papers + 1) & 7;
    else
        return 0;
    colours_set(inks, papers);
    return 1;
}

/* A key that is held counts again after 8 frames, and in a name after 13: 5 of
 * them are the wait below. */
uint8_t key_take(void)
{
    uint8_t c = key_scan();

    if (!c) {
        key_last = 0;
        return 0;
    }
    if (c == key_last && (uint8_t)(frames - key_since) < (key_slow ? 8 : 3))
        return 0;
    key_last = c;
    if (key_colours(c)) {
        frames_wait(15);
        key_since = frames;
        return 0;
    }
    if (key_click)
        tick_sound(CLICK_HALF);
    frames_wait(5);
    key_since = frames;
    return c;
}

void error_sound(void)
{
    tick_sound(ERROR_HALF);
}

static uint8_t key_wait(void)
{
    uint8_t c;

    for (;;) {
        ++seed_time;
        if (clock_new)
            clock_draw();
        if ((c = key_take()) != 0)
            return c;
        if (clock_out && time_ends)
            return '2';
    }
}

/* A filter's first byte is 0 for any key, 0x3n for a name, 0x4n for a list of
 * characters. 0x40 does not take ENTER. */
static uint8_t key_good(uint8_t c, const uint8_t *f)
{
    const uint8_t *p;
    uint8_t i;

    switch (f[0] & 0xF0) {
    case 0:
        return 1;
    case 0x30:
        if (c == 0x0C)
            return 1;
        if (c == 0x0D)
            return key_index >= f[1];
        return c >= 'A' && c <= 'Z' && key_index != f[2];
    default:
        p = message_find(f[4]);
        for (i = *p; i; --i)
            if (p[i] == c) {
                key_index = i;
                return 1;
            }
        key_index = 0;
        return c == 0x0D && f[0] != 0x40;
    }
}

static uint8_t key_filtered(const uint8_t *f, uint8_t places)
{
    uint8_t c;

    for (;;) {
        c = key_wait();
        if (places) {
            if (c == 0x08) { go_left(); continue; }
            if (c == 0x09) { go_right(); continue; }
            if (c == 0x0B) { go_up(); continue; }
            if (c == 0x0A) { go_down(); continue; }
        }
        if (key_good(c, f))
            return c;
        error_sound();
    }
}

uint8_t key_get(uint8_t filter)
{
    uint8_t c = key_filtered(FILTER(filter), 0);

    if (key_echo && c != 0x0D && c != 0x0C)
        put(c);
    return c;
}

uint8_t key_place(uint8_t filter)
{
    return key_filtered(FILTER(filter), 1);
}

/* --- prompts --------------------------------------------------------------- */

uint8_t *ask_buffer;

static void ask_text(const uint8_t *f)
{
    uint8_t n = 0, c;

    key_slow = 1;
    for (;;) {
        key_index = n;
        c = key_filtered(f, 0);
        if (c == 0x0D)
            break;
        if (c == 0x0C) {
            if (n) {
                ask_buffer[--n] = ' ';
                go_left();
                put(' ');
                go_left();
            }
        } else {
            put(c);
            ask_buffer[n++] = c;
        }
    }
    key_index = n;
    key_slow = 0;
}

uint8_t ask(uint8_t prompt)
{
    const uint8_t *p = PROMPT(prompt), *f = FILTER(p[5]), *text;
    uint8_t name = (f[0] & 0xF0) == 0x30, was = cursor_on, end = left;
    uint8_t c = 0, n;

    go_to(p[0], p[1]);
    cursor(0);
    if (p[2] == 6) {
        text = text_buffer(p[3]);
        n = text_length(text);
    } else {
        text = message_find(p[3]);
        n = *text++;
    }
    put_centred(text, n, name ? f[2] : 1, &end);
    x = (end & 0xF8) + 2 * w;
    y = y < top + h ? bottom : y - h;
    cursor(was);
    if (name)
        ask_text(f);
    else {
        c = key_filtered(f, 0);
        if (key_echo && c != 0x0D && c != 0x0C)
            put(c);
    }
    return c;
}
