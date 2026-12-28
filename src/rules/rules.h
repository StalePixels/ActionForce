/* The rules of the game. They run once for each frame of the display and work in
 * pixels. They change the state and never the picture. With HOST they compile on a
 * computer too, for test/rules/. Nothing here has a header of the Next. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the map ---------------------------------------------------------------
 *
 * A level is MAP_W x MAP_H cells of 8 x 8 pixels, a code of a character each.
 * The jeep can read one column after the 256 that a level has, so a row has 288. */
#define MAP_W   288
#define MAP_H   24
#define MAP_SIZE (MAP_W * MAP_H)
#define VIEW_W  26              /* the window, in cells */
#define VIEW_H  11
#define MAN_X   88              /* the man's place in the window, in pixels */

/* The original's data, as the rules see it: AT(a) is the byte at address a of
 * the original. TABLES_* is the part that they read during a level, SCREENS_*
 * the part that makes one. */
#define TABLES_FIRST  0xC200
#define SCREENS_FIRST 0x8200
#ifdef HOST
extern uint8_t land[MAP_SIZE], orig[65536];
#define AT(a)     (orig[a])
#define SCR(a)    (orig[a])
#define screens_in()
#define tables_in()
#else
#define land      ((uint8_t *)0x6000)
#define AT(a)     (*(uint8_t *)((a) - TABLES_FIRST + 0x4000))
#define SCR(a)    (*(uint8_t *)((a) - SCREENS_FIRST + 0x4000))
void screens_in(void);
void tables_in(void);
#endif

/* --- time ------------------------------------------------------------------
 *
 * A unit is 1/300 second: a frame has 6 at 50 Hz and 5 at 60 Hz. The original
 * moves 8 pixels in a pass of 36 units, so everything moves 2/9 pixel in a unit. */
#define PASS    36
extern uint8_t units;           /* of a frame */

/* --- the state, in pixels of the level -------------------------------------*/

#define SHOTS   10
#define MISSILES 40             /* of all levels together */

typedef struct { uint8_t on, x; uint8_t y, right; } shot_t;     /* x is in the window */

typedef struct {
    uint16_t at;                /* the address of its way in the original */
    int16_t x, y;
    int8_t dx, dy;              /* cells to the next place of its way */
    uint8_t time;               /* units since the last one */
} missile_t;

extern int16_t man_x;           /* the left edge of the window: he is MAN_X further on */
extern int16_t man_y;
extern int8_t flight;           /* 1 he flies to the right, -1 to the left, 0 he hangs */
extern uint8_t facing_left;
extern uint8_t turning;         /* units to the end of a turn */
extern uint8_t drowning;        /* pictures of the splash that were shown, and 1 */
extern uint8_t fuel, ammo, low; /* low: the panel says that the fuel is low */
extern uint8_t girder;          /* he carries a piece of bridge */
extern int16_t jeep_x;
extern uint8_t jeep_runs;
extern uint8_t level, lives;    /* level: 1 to 8 */
extern uint8_t chars;           /* the level's set of characters: 0 or 1 */
extern uint16_t score;
extern uint8_t missiles, missile_first;     /* those of this level */
extern shot_t shots[SHOTS];
extern missile_t missile[MISSILES];

/* Where a missile is now. */
int16_t missile_x(const missile_t *t);
int16_t missile_y(const missile_t *t);

#define JEEP_Y  144
#define MAN_LOW 152             /* the lowest place of the man */
/* The first 104 pixels below 32 move the window, and the rest moves him in it. */
uint8_t window_y(void);

/* --- what the rules do -----------------------------------------------------*/

#define KEY_RIGHT 0x01
#define KEY_LEFT  0x02
#define KEY_DOWN  0x04
#define KEY_UP    0x08
#define KEY_FIRE  0x10

/* The results of a frame. */
#define GO_ON     0
#define NO_FUEL   1
#define CRASHED   2
#define JEEP_LOST 3
#define DROWNED   4
#define ARRIVED   5

void rules_start(void);         /* once: the missiles are at the start of their ways */
void game_new(void);            /* level 1, no points, 4 lives */
void level_make(void);          /* the map of `level`, and the man at its start */
uint8_t frame(uint8_t keys);
uint8_t level_next(void);       /* after a level or a life: 0 when no life is left */
void life_lost(void);
void man_start(void);           /* level_make calls it */

/* --- what the rules need ---------------------------------------------------*/

void shot_sound(void);
void score_new(void);           /* the score has changed: the panel shows it */

#endif
