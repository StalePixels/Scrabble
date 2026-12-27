/* Start-up, then the game. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <errno.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/core.h"
#include "game/rules.h"
#include "game/state.h"
#include "game/turn.h"
#include "screen/screen.h"

uint8_t v[V_SIZE], texts[256], seed_time;
uint16_t seed;
uint8_t patience, far_value, slot_a, slot_b;

/* --- the banks ------------------------------------------------------------- */

void far_rules(void (*fn)(void))
{
    sp_far16((sp_far16_fn_t)fn, SP_BANK16(RULES_BANK));
}

uint8_t far_rules_u8(uint8_t (*fn)(void))
{
    return (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)fn, SP_BANK16(RULES_BANK));
}

uint8_t *text_buffer(uint8_t n)
{
    uint8_t *p = texts + 4 + 2 * n;

    return texts + (uint16_t)(*(uint16_t *)p - TEXTS_FIRST);
}

static uint8_t dict_page;               /* 0: the ROM is there */

void dict_map(uint8_t second)
{
    uint8_t page = second ? DATA_WORDS + 2 : DATA_WORDS;

    if (page != dict_page) {
        dict_page = page;
        sp_mmu_slot_map(0, page);
        sp_mmu_slot_map(1, page + 1);
    }
}

static void rom_map(void)
{
    dict_page = 0;
    sp_mmu_slot_map(0, 0xFF);
    sp_mmu_slot_map(1, 0xFF);
}

void page_copy(uint8_t page, uint16_t from, void *to, uint16_t n)
{
    sp_mmu_slot_map(0, page);
    memcpy(to, (const void *)from, n);
    rom_map();
}

uint8_t search_poll(void)
{
    if (!key_down && !clock_new && !clock_out)
        return 0;
    return (uint8_t)(uint16_t)sp_far16(screen_poll, SP_BANK16(SCREEN_BANK));
}

void search_show_word(void)
{
    sp_far16(screen_word, SP_BANK16(SCREEN_BANK));
}

void search_show_place(void)
{
    sp_far16(screen_place, SP_BANK16(SCREEN_BANK));
}

/* --- drawing --------------------------------------------------------------- */

font_t fonts[3] = {
    { 10, 10, 2, 16, 102, 51 }, { 20, 20, 4, 24, 33, 17 }, { 6, 8, 6, 8, 74, 74 }
};

void fonts_find(void)
{
    static const uint8_t first[3] = { PIC_BOARD_1, PIC_TITLE_1, PIC_TEXT_1 };
    uint8_t i, j;
    pic_t pic;

    for (i = 0; i != 3; ++i)
        for (j = 0; j != 2; ++j) {
            if (i == FONT_TEXT && j)
                break;
            pic_get(first[i] + j, &pic);
            fonts[i].page[j] = pic.page;
            fonts[i].at[j] = pic.off + 0xE000;
        }
}

static const uint8_t *glyph_find(const font_t *f, uint8_t n)
{
    uint8_t half = 0;

    --n;
    if (n >= f->split) {
        n -= f->split;
        half = 1;
    }
    sp_mmu_slot_map(7, f->page[half]);
    return (const uint8_t *)(f->at[half] + (uint16_t)n * (uint16_t)(f->row * f->height));
}

void glyph_draw(uint8_t font, uint8_t n, uint8_t x, uint8_t y)
{
    const font_t *f = &fonts[font];
    uint8_t old6 = sp_mmu_slot_get(6), old7 = sp_mmu_slot_get(7);
    const uint8_t *from;
    uint8_t *to;
    uint8_t i, rest;

    if (n && n <= f->count) {
        from = glyph_find(f, n);
        rest = f->width - f->first;
        for (i = f->height; i; --i, ++y, from += f->row) {
            if (i == f->height || !(y & 31))
                ZXN_WRITE_MMU6(SPO_PAGE_L2 + (y >> 5));
            to = (uint8_t *)(0xC000 | ((uint16_t)(y & 31) << 8) | x);
            memcpy(to, from, f->first);
            if (rest)
                memcpy(to + f->first, from + 8, rest);
        }
    }
    ZXN_WRITE_MMU6(old6);
    sp_mmu_slot_map(7, old7);
}

uint8_t pattern[256];

/* `to` is below 0xE000. */
void glyph_copy(uint8_t font, uint8_t n, uint8_t *to, uint8_t stride)
{
    const font_t *f = &fonts[font];
    uint8_t old7 = sp_mmu_slot_get(7), i;
    const uint8_t *from = glyph_find(f, n);

    for (i = f->height; i; --i, to += stride, from += f->row) {
        memcpy(to, from, f->first);
        if (f->width != f->first)
            memcpy(to + f->first, from + 8, f->width - f->first);
    }
    sp_mmu_slot_map(7, old7);
}

void rect_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t old6 = sp_mmu_slot_get(6);
    uint8_t *to;

    for (; h; --h, ++y) {
        ZXN_WRITE_MMU6(SPO_PAGE_L2 + (y >> 5));
        to = (uint8_t *)(0xC000 | ((uint16_t)(y & 31) << 8) | x);
        memset(to, colour, w ? w : 256);
    }
    ZXN_WRITE_MMU6(old6);
}

/* --- the interrupt --------------------------------------------------------- */

volatile uint8_t frames, key_rows[8], key_down;
uint8_t video_60;
volatile uint8_t clock_on, clock_new, clock_out;
uint8_t clock_used, clock_now[6], clock_limit[4];

__sfr __banked __at 0xFEFE row_0;
__sfr __banked __at 0xFDFE row_1;
__sfr __banked __at 0xFBFE row_2;
__sfr __banked __at 0xF7FE row_3;
__sfr __banked __at 0xEFFE row_4;
__sfr __banked __at 0xDFFE row_5;
__sfr __banked __at 0xBFFE row_6;
__sfr __banked __at 0x7FFE row_7;

/* The clock is four characters, seconds first, as the original keeps it. */
static void clock_count(void)
{
    uint8_t i, *p = clock_now;

    if (*p) {
        --*p;
        return;
    }
    *p++ = video_60 ? 59 : 49;
    for (;;) {
        if (++*p != '9' + 1)
            break;
        *p++ = '0';
        if (++*p != '6')
            break;
        *p++ = '0';
        if (p == clock_now + 5)
            break;
    }
    clock_new = 1;
    for (i = 0; i != 4; ++i)
        if (clock_now[1 + i] != clock_limit[i])
            return;
    clock_out = 1;
    clock_on = 0;
    memset(clock_now + 1, '0', 4);
}

static void on_frame(void)
{
    uint8_t any;

    ++frames;
    key_rows[0] = ~row_0 & 0x1F;
    key_rows[1] = ~row_1 & 0x1F;
    key_rows[2] = ~row_2 & 0x1F;
    key_rows[3] = ~row_3 & 0x1F;
    key_rows[4] = ~row_4 & 0x1F;
    key_rows[5] = ~row_5 & 0x1F;
    key_rows[6] = ~row_6 & 0x1F;
    key_rows[7] = ~row_7 & 0x1F;
    any = (key_rows[0] & 0x1E) | key_rows[1] | key_rows[2] | key_rows[3]
        | key_rows[4] | key_rows[5] | key_rows[6] | (key_rows[7] & 0x1D);
    key_down = any;
    if (clock_on)
        clock_count();
}

static uint8_t vectors[64];

void interrupts_on(void)
{
    video_60 = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), on_frame);
}

/* --- files ----------------------------------------------------------------- */

char file_name[13];

/* The file has the parts that the original saves: the state up to the delays,
 * the names, the clock, and if the clock is used. */
#define SAVED_STATE  0x05D7
#define SAVED_NAMES  40

static uint8_t file_parts(uint8_t mode)
{
    uint8_t h, bad = 1, used = clock_used;

    intrinsic_di();
    rom_map();
    errno = 0;
    h = esx_f_open(file_name, mode);
    if (!errno) {
        if (mode & ESX_MODE_WRITE) {
            bad = esx_f_write(h, v, SAVED_STATE) != SAVED_STATE
                || esx_f_write(h, text_buffer(1), SAVED_NAMES) != SAVED_NAMES
                || esx_f_write(h, clock_now, 6) != 6
                || esx_f_write(h, &used, 1) != 1;
        } else {
            bad = esx_f_read(h, v, SAVED_STATE) != SAVED_STATE
                || esx_f_read(h, text_buffer(1), SAVED_NAMES) != SAVED_NAMES
                || esx_f_read(h, clock_now, 6) != 6
                || esx_f_read(h, &used, 1) != 1;
            clock_used = used;
        }
        esx_f_close(h);
    }
    intrinsic_ei();
    return bad;
}

uint8_t file_save(void)
{
    return file_parts(ESX_MODE_WRITE | ESX_MODE_OPEN_CREAT_TRUNC);
}

uint8_t file_load(void)
{
    return file_parts(ESX_MODE_READ | ESX_MODE_OPEN_EXIST);
}

/* --- the speaker, and the end ---------------------------------------------- */

static void half_period(uint16_t n)
{
    while (n--)
        intrinsic_nop();
}

void tick_sound(uint16_t half)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x00);
    z80_outp(0x00FE, 0x10);
    half_period(half);
    z80_outp(0x00FE, 0x00);
    half_period(half);
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    intrinsic_ei();
}

void machine_reset(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_RESET, RR_SOFT_RESET);
    for (;;)
        ;
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    if (load_group(GROUP_STATE) == SPO_OK && load_group(GROUP_WORDS) == SPO_OK && load_group(GROUP_GLYPHS) == SPO_OK) {
        page_copy(DATA_STATE, 0, v, V_SIZE);
        fonts_find();
        interrupts_on();
        sp_far16(screen_run, SP_BANK16(SCREEN_BANK));
    }
    machine_reset();
    return 0;
}
