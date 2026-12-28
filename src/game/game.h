/* What main memory and the banks call of each other. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

/* --- main memory -----------------------------------------------------------*/

extern volatile uint8_t frames; /* counts the frame interrupts */
extern uint8_t sixty;           /* the display has 60 frames a second */
extern uint8_t controls;        /* 1 Kempston, 2 Sinclair, 3 keyboard, 4 cursor */

void game_load(void);           /* start.c: once, after boot_run */
void flow_run(void);            /* flow.c: the game, for ever */
void wait50(uint8_t n);         /* n fiftieths of a second */
uint8_t frames_of(uint8_t n);   /* so many frames of the display, with the rest kept */
uint8_t keys_read(void);        /* KEY_* of rules.h, by `controls` */
uint8_t any_key(void);
uint8_t play(void);             /* a frame of a level: a result of rules.h */

/* sound.asm: the speaker, at 3.5 MHz with interrupts off. */
void sound_up(void);            /* the pitch rises, an eighth of a second */
void sound_down(void);
void sound_shot(void);

/* tune.asm. Plays the original's tune until a key is down. */
void tune_play(void);

/* --- bank view: view(what, a, b, c) ----------------------------------------*/

enum {
    V_PREPARE,          /* once: tiles, sprites, copper */
    V_LEVEL,            /* the picture of a new level */
    V_MAKE, V_SHOW,     /* the next frame, and after the interrupt */
    V_SHUTTER,          /* the picture falls, and black comes from above */
    V_TEXT,             /* a: the address of a text in the original, at b, c */
    V_CHAR,             /* a: a character of it, at b, c */
    V_NUMBER,           /* a: 5 digits, at b, c */
    V_SCORE, V_LIVES, V_NOTICE,         /* V_NOTICE a: a text in the place of the score */
    V_PANEL,            /* the panel comes in */
    V_PAGE,             /* an empty page for the title */
    V_LOGO,             /* the name turns in, at b, c */
    V_FACE,
    V_BLANK,            /* b, c: 8 x 16 pixels in the background's colour */
    V_CYCLE,            /* a: the colours of the letters move on; 0 puts them back */
    V_SCROLL            /* a: a character for the running text, or 0xFFFF: one pixel */
};

typedef struct { uint8_t what, b, c; uint16_t a; } view_t;
void *view_entry(void *v);
void view(uint8_t what, uint16_t a, uint8_t b, uint8_t c);

/* --- bank rules ------------------------------------------------------------*/

enum { R_START, R_GAME, R_LEVEL, R_FRAME, R_LOST, R_NEXT };
uint8_t rules(uint8_t what, uint8_t keys);
void *rules_entry(void *what);

#endif
