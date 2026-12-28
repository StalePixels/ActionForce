/* What the files of bank `view` share. */
#ifndef VIEW_VIEW_H
#define VIEW_VIEW_H

#include <stdint.h>
#include "game/game.h"

/* blit.asm */
void sprites_send(const uint8_t *attributes, uint8_t count) __z88dk_callee;     /* 5 bytes for each */
void row_turn(uint8_t *row) __z88dk_fastcall;           /* 8 pixels of 4 bits, one to the left */
void cells_row(uint8_t *to, const uint8_t *codes, const uint8_t *attributes) __z88dk_callee;    /* 27 cells */
void row_left(uint8_t *row) __z88dk_fastcall;           /* 256 pixels, one to the left */

/* view.c */
extern uint8_t level_on;        /* the window shows the level */
void window_off(void);
void sides(uint8_t on);

/* panel.c */
void panel_start(void);
void window_wipe(void);         /* no text in the window */
void panel_entry(view_t *v);

extern uint8_t sky_colours[];   /* main memory: 160 bytes for each sky */

#endif
