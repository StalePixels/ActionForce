/* The map of a level, from the original's screens. Eight screens stand side by
 * side. A screen is a list of things, and a thing is cells with gaps between. */
#include <string.h>
#include "rules/rules.h"

#define T_SCREENS 0xD5B8        /* 8 numbers of screens for each level */
#define T_WORDS   0xD783
#define P_THINGS  0xD3DB        /* the addresses of the two lists */
#define P_SCREENS 0xD3DD
#define THING_SCREEN 0xFF       /* the entry is another screen */

static uint16_t base_things, base_screens;
#ifdef HOST
static uint8_t screen[768];
#else
#define screen ((uint8_t *)0x7C00)      /* after the map */
#endif

static uint16_t scr_word(uint16_t a)
{
    return SCR(a) | (uint16_t)SCR(a + 1) << 8;
}

/* The address of entry n of a list. Each starts with its length. */
static uint16_t entry(uint16_t a, uint8_t n)
{
    for (; n; --n)
        a += 2 + scr_word(a);
    return a;
}

static void thing(uint8_t n, uint16_t at)
{
    uint16_t a = entry(base_things, n);
    int16_t left = scr_word(a);
    uint8_t c;

    a += 2;
    for (; left; --left) {
        if (at >= 768)
            return;
        c = SCR(a++);
        if (c)
            screen[at++] = c;
        else {
            at += SCR(a++);
            --left;
        }
    }
}

static void screen_make(uint8_t n)
{
    uint16_t a = entry(base_screens, n);
    int16_t left = scr_word(a);
    uint8_t what, d;

    a += 2;
    for (; left; left -= 3, a += 3) {
        what = SCR(a);
        d = SCR(a + 2);
        if (what == THING_SCREEN)
            screen_make(SCR(a + 1));
        else {
            chars = d & 0x40 ? 1 : 0;
            thing(what, SCR(a + 1) | (uint16_t)(d & 3) << 8);
        }
    }
}

static uint16_t word_at(uint16_t a)
{
    return AT(a) | (uint16_t)AT(a + 1) << 8;
}

void level_make(void)
{
    uint8_t n, y, s, screens[8];
    uint8_t *p, *q;
    uint16_t list;

    base_things = word_at(P_THINGS);
    base_screens = word_at(P_SCREENS);
    for (n = 0; n != 8; ++n)
        screens[n] = AT(T_SCREENS + 8 * (level - 1) + n);

    missile_first = missiles = 0;
    for (n = 0; n != level; ++n) {
        missile_first += missiles;
        list = word_at(T_WORDS + 2 * n);
        for (missiles = 0; word_at(list); list += 2)
            ++missiles;
    }

    screens_in();
    for (s = 0; s != 8; ++s) {
        screen_make(screens[s]);
        p = land + 32 * s;
        q = screen;
        for (y = MAP_H; y; --y, p += MAP_W, q += 32)
            memcpy(p, q, 32);
    }
    tables_in();

    man_start();
}
