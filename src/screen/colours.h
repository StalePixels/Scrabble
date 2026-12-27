/* The indexes of the palette that the program uses itself. tools/art/palette.py
 * has the others. */
#ifndef COLOURS_H
#define COLOURS_H

#include <stdint.h>

#define C_PAPER  1              /* behind the texts */
#define C_INK    8              /* 8 of them, a ramp down the rows of a letter */

void colours_begin(void);
/* The player's choice, 0 to 7 each. 7 and 0 are the colours of the start. */
void colours_set(uint8_t ink, uint8_t paper);

#endif
