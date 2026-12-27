/* Bank screen: windows, texts, keys, and the course of the game. */
#ifndef SCREEN_H
#define SCREEN_H

#include <stdint.h>

#define TEXTS_FIRST 0xCA2E      /* the original's text buffers */

void *screen_run(void);         /* the program; it returns when the player ends it */

/* From the search, through main memory. */
void *screen_poll(void);
void *screen_word(void);
void *screen_place(void);

#endif
