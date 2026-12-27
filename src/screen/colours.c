#include <stdint.h>
#include <arch/zxn.h>

#include "palette/palette.h"
#include "sprite/sprite.h"
#include "spooge.h"
#include "colours.h"

#define L2   RPC_SELECT_LAYER_2_PALETTE_0
#define SPR  RPC_SELECT_SPRITES_PALETTE_0

/* Red, green and blue as 0 or 1, in the order of the Spectrum's colours. */
#define RED(c)   ((c) >> 1 & 1)
#define GREEN(c) ((c) >> 2 & 1)
#define BLUE(c)  ((c) & 1)

void colours_begin(void)
{
    load_palette(SET_COMMON, L2);
    load_palette(SET_COMMON, SPR);
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_layers_set(0x01);            /* sprites on, over Layer 2 */
}

void colours_set(uint8_t ink, uint8_t paper)
{
    uint8_t i, level;

    if (ink == 7 && !paper) {
        colours_begin();
        return;
    }
    for (i = 0; i != 8; ++i) {
        level = 7 - (i >> 1);
        sp_pal_9bit_set(L2, C_INK + i, sp_rgb333_to_9bit(RED(ink) * level, GREEN(ink) * level, BLUE(ink) * level));
    }
    sp_pal_9bit_set(L2, C_PAPER, sp_rgb333_to_9bit(RED(paper) * 3, GREEN(paper) * 3, BLUE(paper) * 3));
}
