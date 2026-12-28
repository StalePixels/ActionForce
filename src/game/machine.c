/* Main memory: the time, the keys, and the ways into the banks. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "rules/rules.h"
#include "game/game.h"
#include "game/pages.h"
#include "spooge.h"

volatile uint8_t frames;
uint8_t sixty;
uint8_t controls = 1;
uint8_t sky_colours[160 * SKY_COUNT];

static uint8_t noticed;                 /* the panel says that the fuel is low */

/* --- time ------------------------------------------------------------------*/

uint8_t frames_of(uint8_t n)
{
    static uint8_t rest;
    uint8_t out = n;

    if (!sixty)
        return n;
    for (; n; --n)
        if (++rest == 5) {
            rest = 0;
            ++out;
        }
    return out;
}

void wait50(uint8_t n)
{
    for (n = frames_of(n); n; --n)
        intrinsic_halt();
}

/* --- the banks -------------------------------------------------------------*/

void view(uint8_t what, uint16_t a, uint8_t b, uint8_t c)
{
    static view_t v;

    v.what = what;
    v.a = a;
    v.b = b;
    v.c = c;
    sp_far16_ptr(view_entry, &v, SP_BANK16(BANK_VIEW));
}

uint8_t rules(uint8_t what, uint8_t keys)
{
    return (uint8_t)(uint16_t)sp_far16_ptr(rules_entry, (void *)((uint16_t)keys << 8 | what), SP_BANK16(BANK_RULES));
}

void screens_in(void)
{
    ZXN_WRITE_MMU2(PAGE_SCREENS);
}

void tables_in(void)
{
    ZXN_WRITE_MMU2(PAGE_TABLES);
}

/* --- what the rules call ---------------------------------------------------*/

/* One frame of a level: the rules for each frame that has gone by, one as a rule,
 * then the picture. It shows with the next interrupt. */
uint8_t play(void)
{
    static uint8_t seen;
    uint8_t n = frames - seen, r = 0, k = keys_read();

    if (!n || n > 4)
        n = 1;                                  /* after a wait: from now on */
    seen = frames;
    do
        r = rules(R_FRAME, k);
    while (--n && !r);
    if (low != noticed) {
        noticed = low;
        if (low)
            view(V_NOTICE, 0xD724, 0, 0);
    }
    if (r)
        return r;
    view(V_MAKE, 0, 0, 0);
    if (frames == seen)
        intrinsic_halt();
    view(V_SHOW, 0, 0, 0);
    return 0;
}

void shot_sound(void)
{
    sound_shot();
}

void score_new(void)
{
    if (!low)
        view(V_SCORE, 0, 0, 0);
}

/* --- keys ------------------------------------------------------------------*/

#define row(high) ((uint8_t)~z80_inp((uint16_t)(high) << 8 | 0xFE))

uint8_t any_key(void)
{
    return row(0x00) & 0x1F;
}

uint8_t keys_read(void)
{
    uint8_t v, out = 0;

    switch (controls) {
    case 1:
        return z80_inp(0x001F) & 0x1F;
    case 2:                                     /* 1 to 5 */
        v = row(0xF7);
        if (v & 0x10) out = KEY_FIRE;
        if (v & 0x01) out |= KEY_LEFT;
        if (v & 0x02) out |= KEY_RIGHT;
        if (v & 0x08) out |= KEY_UP;
        if (v & 0x04) out |= KEY_DOWN;
        return out;
    case 3:                                     /* P, I, 1, A, and the lowest row for fire */
        v = row(0xDF);
        if (v & 0x01) out = KEY_RIGHT;
        if (v & 0x04) out |= KEY_LEFT;
        if (row(0xFD) & 0x01) out |= KEY_DOWN;
        if (row(0xF7) & 0x01) out |= KEY_UP;
        if (!(row(0x7E) & 0x1F))
            return out;
        /* The original looks for two opposite keys only when he fires. */
        if ((out & (KEY_LEFT | KEY_RIGHT)) == (KEY_LEFT | KEY_RIGHT))
            out &= ~(KEY_LEFT | KEY_RIGHT);
        if ((out & (KEY_UP | KEY_DOWN)) == (KEY_UP | KEY_DOWN))
            out &= ~(KEY_UP | KEY_DOWN);
        return out | KEY_FIRE;
    default:                                    /* the cursor keys and 0 */
        if (row(0xF7) & 0x10) out = KEY_LEFT;
        v = row(0xEF);
        if (v & 0x10) out |= KEY_DOWN;
        if (v & 0x08) out |= KEY_UP;
        if (v & 0x04) out |= KEY_RIGHT;
        if (v & 0x01) out |= KEY_FIRE;
        return out;
    }
}
