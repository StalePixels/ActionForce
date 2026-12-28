/* The picture. It reads the state of the rules and never changes it.
 *
 * The level is on the tilemap, over a sky on Layer 2. The copper shows the sky's
 * bank of Layer 2 in the rows of the window only. In all other rows Layer 2 is
 * the panel. What moves is on sprites, and so are the sides of the panel, which
 * hide what goes out of the window. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "copper/copper.h"
#include "dma/dma.h"
#include "rules/rules.h"
#include "game/game.h"
#include "game/pages.h"
#include "view/view.h"
#include "spooge.h"

#define WIN_X   24              /* the window on the display */
#define WIN_Y   40
#define WIN_W   208
#define WIN_H   88
#define COLS    (VIEW_W + 1)    /* one more of each is there while the picture moves */
#define ROWS    (VIEW_H + 1)
#define T_COL   7               /* the window's first cell in the tilemap */
#define T_ROW   9

/* Sprites, the first in front. */
#define S_SIDES   0
#define S_MAN     24
#define S_SHOTS   28
#define S_JEEP    38
#define S_ROCKETS 40            /* two for each */
#define S_COUNT   56
/* 4-bit patterns, as halves of 128 bytes. The sides have the first 48. */
#define P_MAN     48
#define P_JEEP    100
#define P_ROCKET  104
#define P_SHOT    108
/* Groups of the sprite palette: tools/art/figures.py. */
#define G_MAN     5
#define G_MARK    6
#define G_ARMY    7
#define G_WHITE   8
#define G_SPLASH  10

/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form is the array alone. */
static uint8_t attr_body[512], art_body[256];
static uint8_t *const attr_all = attr_body;     /* the attribute of each cell, for both sets */
static uint8_t *const art = art_body;           /* 16 x 16 pixels */
static uint8_t *attr_now;                       /* those of the level's set */
static uint8_t sprite_body[S_COUNT * 5];
static uint8_t *const sprite = sprite_body;
static uint8_t which;                   /* the tilemap that is shown */
static uint8_t set;                     /* the level's set of characters */
uint8_t level_on;                       /* the window shows the level */
static const uint8_t sky_of[8] = { 0, 1, 2, 0, 3, 3, 4, 5 };

static int16_t cam_x;           /* the first pixel of the window in the level */
static uint8_t cam_y;
static uint16_t drift;          /* frames of this level */

/* --- the registers of a frame ----------------------------------------------*/

static uint8_t r_x, r_y;                /* the tilemap's scroll */
static uint8_t r_sky_x, r_sky_y, r_bank;

static uint16_t list[9];

static void copper_make(void)
{
    list[0] = SP_COPPER_WAIT(WIN_Y - 1, 33);
    list[1] = SP_COPPER_MOVE(0x12, r_bank);
    list[2] = SP_COPPER_MOVE(0x16, r_sky_x);
    list[3] = SP_COPPER_MOVE(0x17, r_sky_y);
    list[4] = SP_COPPER_WAIT(WIN_Y + WIN_H - 1, 33);
    list[5] = SP_COPPER_MOVE(0x12, 9);
    list[6] = SP_COPPER_MOVE(0x16, 0);
    list[7] = SP_COPPER_MOVE(0x17, 0);
    list[8] = SP_COPPER_HALT;
}

/* After the interrupt: the beam is below the window. */
static void send(void)
{
    ZXN_NEXTREGA(0x30, r_x);
    ZXN_NEXTREGA(0x31, r_y);
    ZXN_NEXTREGA(0x6E, which ? 0x0A : 0x00);
    sp_copper_load(0, list, 9);
    sprites_send(sprite, S_COUNT);
}

static void frame_wait(void)
{
    intrinsic_halt();
}

/* --- sprites ---------------------------------------------------------------*/

/* While the picture falls, nothing comes in behind its upper edge. */
static uint8_t falling;

static void put(uint8_t slot, int16_t x, int16_t y, uint8_t half, uint8_t group)
{
    uint8_t *p = sprite + 5 * slot;

    if (x < 0 || x > 247 || y < 17 || y > 135 || (falling && y < WIN_Y + falling)) {
        p[3] = 0x40;
        return;
    }
    x += 32;
    p[0] = (uint8_t)x;
    p[1] = (uint8_t)(y + 32);
    p[2] = group << 4 | (uint8_t)(x >> 8);
    p[3] = 0xC0 | half >> 1;
    p[4] = half & 1 ? 0xC0 : 0x80;
}

static void hide(uint8_t slot)
{
    sprite[5 * slot + 3] = 0x40;
}

static void hide_all(void)
{
    uint8_t n;

    for (n = S_MAN; n != S_COUNT; ++n)
        hide(n);
}

static void art_clear(void)
{
    memset(art, PIC_TRANSPARENT, 256);
}

/* Pixels from a picture into the art, at ax, ay. */
static void art_take(uint8_t pic, uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ax, uint8_t ay)
{
    pic_t p;
    uint8_t *q = art + (uint8_t)(ay << 4) + ax;
    uint16_t at;

    pic_get(pic, &p);
    at = p.off + y * p.w + x;
    for (; h; --h, q += 16, at += p.w) {
        ZXN_WRITE_MMU0(p.page + (uint8_t)(at >> 13));
        memcpy(q, WIN_FROM + (at & 0x1FFF), w);
    }
}

static void art_cell(uint8_t code, uint8_t ax, uint8_t ay)
{
    pic_t p;
    uint8_t y;

    pic_get(code & 0x80 ? PIC_CELLS0_HIGH : PIC_CELLS0_LOW, &p);
    ZXN_WRITE_MMU0(p.page);
    for (y = 0; y != 8; ++y)
        memcpy(art + (uint8_t)((ay + y) << 4) + ax, WIN_FROM + p.off + ((uint16_t)(code & 0x7F) << 6) + (y << 3), 8);
}

static void art_send4(uint8_t half)
{
    uint8_t n = 0, a, b;

    z80_outp(0x303B, half >> 1 | (half & 1 ? 0x80 : 0));
    do {
        a = art[n++];
        b = art[n++];
        a = a == PIC_TRANSPARENT ? 0 : a << 4;
        if (b != PIC_TRANSPARENT)
            a |= b & 0x0F;
        z80_outp(0x005B, a);
    } while (n);
}

static void art_send8(uint8_t pattern)
{
    uint8_t n = 0;

    z80_outp(0x303B, pattern);
    do
        z80_outp(0x005B, art[n] == PIC_TRANSPARENT ? 0xE0 : art[n]);
    while (++n);
}

static void sprites_make(void)
{
    /* the jeep: its upper cells, and its lower ones with both pictures of the wheels */
    static const uint8_t parts[12] = { 0xC0, 0xC1, 0xC2, 0, 0xE0, 0xE1, 0xE2, 0xE3, 0xE2, 0xE1, 0xE0, 0xE3 };
    uint8_t n, q, y, *p;
    const uint8_t *c;

    /* the sides of the panel: two columns of 6 at the left, and at the right */
    for (n = 0; n != 24; ++n) {
        art_clear();
        q = n >> 2;
        y = WIN_Y + (q << 4);
        switch (n & 3) {
        case 0: art_take(PIC_PANEL_SCREEN, 0, y, 16, 16, 0, 0); q = 0; break;
        case 1: art_take(PIC_PANEL_SCREEN, 16, y, 8, 16, 0, 0); q = 16; break;
        case 2: art_take(PIC_PANEL_SCREEN, 232, y, 8, 16, 8, 0); q = 224; break;
        default: art_take(PIC_PANEL_SCREEN, 240, y, 16, 16, 0, 0); q = 240;
        }
        art_send8(n);
        p = sprite + 5 * n;
        p[0] = q + 32;
        p[1] = y + 32;
        p[2] = q >= 224;
        p[3] = 0xC0 | n;
        p[4] = 0;
    }
    /* the man: 13 pictures of 24 x 24 */
    for (n = 0; n != 13; ++n)
        for (q = 0; q != 4; ++q) {
            art_clear();
            art_take(PIC_MAN_FLY0 + n, q & 1 ? 16 : 0, q & 2 ? 16 : 0, q & 1 ? 8 : 16, q & 2 ? 8 : 16, 0, 0);
            art_send4(P_MAN + 4 * n + q);
        }
    for (n = 0; n != 2; ++n)
        for (q = 0; q != 2; ++q) {
            art_clear();
            c = parts;
            c += 2 * q;
            for (y = 0; y != 2; ++y, ++c) {
                if (*c)
                    art_cell(*c, y << 3, 0);
                art_cell(c[4 + 4 * n], y << 3, 8);
            }
            art_send4(P_JEEP + 2 * n + q);
        }
    /* a missile: 8 x 24 */
    for (n = 0; n != 2; ++n) {
        art_clear();
        art_cell(0xCC, 0, 0);
        art_cell(0xEC, 0, 8);
        art_send4(P_ROCKET + 2 * n);
        art_clear();
        art_cell(n ? 0xEB : 0xCB, 0, 0);
        art_send4(P_ROCKET + 2 * n + 1);
    }
    /* a shot */
    art_clear();
    for (n = 1; n != 7; ++n) {
        art[16 + n] = 8;
        art[n] = art[32 + n] = n > 1 && n < 6 ? 5 : PIC_TRANSPARENT;
    }
    art_send4(P_SHOT);
}

/* --- the characters as tiles -----------------------------------------------*/

static void cells_make(uint8_t s)
{
    uint8_t half, n, i, a, b, group;
    uint8_t *p, *q = WIN_TO, *to = attr_all + ((uint16_t)s << 8);
    pic_t pic;

    ZXN_WRITE_MMU1(PAGE_CELLS + s);
    for (half = 0; half != 2; ++half) {
        pic_get(PIC_CELLS0_LOW + 2 * s + half, &pic);
        ZXN_WRITE_MMU0(pic.page);
        p = WIN_FROM + pic.off;
        for (n = 0; n != 128; ++n) {
            group = 0;
            for (i = 32; i; --i) {
                a = *p++;
                b = *p++;
                if (a == PIC_TRANSPARENT)
                    a = 0;
                else {
                    group = a & 0xF0;
                    a <<= 4;
                }
                if (b != PIC_TRANSPARENT) {
                    group = b & 0xF0;
                    a |= b & 0x0F;
                }
                *q++ = a;
            }
            *to++ = group;
        }
    }
}

/* The 8 characters of water are rings of 8 pixels. They turn to the left. */
static void water_turn(uint8_t code)
{
    uint8_t *p;
    uint8_t n;

    ZXN_WRITE_MMU1(PAGE_TILES);
    p = WIN_TO + ((uint16_t)code << 5);
    for (n = 8; n; --n, p += 4)
        row_turn(p);
}

/* The nearer water is, the faster it goes. */
static void water_step(void)
{
    static uint8_t wait, n;

    wait += units;
    if (wait < 12)
        return;
    wait -= 12;
    water_turn(0x6F);
    water_turn(0x6D);
    if (++n & 1)
        return;
    water_turn(0x6C);
    water_turn(0x6E);
    water_turn(0x72);
    water_turn(0x73);
    if (n & 2)
        return;
    water_turn(0x70);
    water_turn(0x71);
}

/* --- the map on the tilemap ------------------------------------------------*/

/* The cells of the window go to the tilemap that does not show. */
static void map_draw(void)
{
    uint8_t y;
    const uint8_t *p = land + (uint16_t)(cam_y >> 3) * MAP_W + (uint16_t)(cam_x >> 3);
    uint8_t *q;

    which ^= 1;
    ZXN_WRITE_MMU1(PAGE_TMAP);
    q = WIN_TO + (which ? 0x0A00 : 0) + 80 * T_ROW + 2 * T_COL;
    for (y = ROWS; y; --y, p += MAP_W, q += 80)
        cells_row(q, p, attr_now);
}

/* --- a frame ---------------------------------------------------------------*/

/* The man's picture: 0 and 1 to the right, 5 and 6 to the left, a turn between. */
static uint8_t man_picture(void)
{
    uint8_t n;

    if (drowning)
        return 6 + drowning;
    if (turning) {
        n = turning > 54 ? 0 : turning > 36 ? 1 : turning > 18 ? 2 : 3;
        return facing_left ? 2 + n : n == 3 ? 1 : 4 - n;
    }
    if (facing_left)
        return flight ? 6 : 5;
    return flight ? 0 : 1;
}

/* All that moves. fall: how far the picture has fallen at its end. */
static void things_place(uint8_t fall)
{
    int16_t x, y;
    uint8_t n, f, g;
    missile_t *t;
    shot_t *s;

    falling = fall;
    r_x = (uint8_t)cam_x & 7;
    r_y = (cam_y & 7) - fall;
    r_sky_x = (uint8_t)(cam_x >> 2) + (uint8_t)(drift >> 4);        /* the clouds go on by themselves */
    n = cam_y >> 2;
    r_sky_y = n >= 40 ? n - 40 : 152 + n;

    f = man_picture();
    g = f >= 7 ? G_SPLASH : G_MAN;
    f = P_MAN + (f << 2);
    y = WIN_Y + man_y - cam_y + fall;
    if (!flight && !drowning && drift & 32 && y < WIN_Y + 60)
        ++y;                                    /* he sways where he hangs */
    put(S_MAN, WIN_X + MAN_X, y, f, g);
    put(S_MAN + 1, WIN_X + MAN_X + 16, y, f + 1, g);
    put(S_MAN + 2, WIN_X + MAN_X, y + 16, f + 2, g);
    put(S_MAN + 3, WIN_X + MAN_X + 16, y + 16, f + 3, g);

    for (n = S_SHOTS, s = shots; n != S_SHOTS + SHOTS; ++n, ++s)
        if (s->on)
            put(n, WIN_X + s->x, WIN_Y - 1 + (int16_t)s->y - cam_y + fall, P_SHOT, G_MARK);
        else
            hide(n);

    x = WIN_X + jeep_x - cam_x;
    y = WIN_Y + JEEP_Y - (int16_t)cam_y + fall;
    f = P_JEEP + (jeep_runs && jeep_x & 4 ? 2 : 0);
    put(S_JEEP, x, y, f, G_ARMY);
    put(S_JEEP + 1, x + 16, y, f + 1, G_ARMY);

    f = P_ROCKET + (frames & 2);
    for (n = 0, t = missile + missile_first; n != 8; ++n, ++t) {
        g = S_ROCKETS + (n << 1);
        if (n >= missiles) {
            hide(g);
            hide(g + 1);
            continue;
        }
        x = WIN_X + missile_x(t) - cam_x;
        y = WIN_Y + missile_y(t) - cam_y + fall;
        put(g, x, y, f, G_WHITE);
        put(g + 1, x, y + 16, f + 1, G_MARK);
    }
    copper_make();
}

/* The four colours of the rotor go round, so its blades run in every frame. */
static void rotor_turn(void)
{
    static const uint8_t blades[8] = { 0xFF, 0xB6, 0x49, 0x24, 0xFF, 0xB6, 0x49, 0x24 };
    static const uint8_t places[4] = { 16 * G_MAN + 4, 16 * G_MAN + 8, 16 * G_MAN + 9, 16 * G_MAN + 15 };
    const uint8_t *b = blades, *p = places;     /* WORKAROUND(z88dk #3217): blades + n warns in a bank */
    uint8_t n = frames & 3;

    while (n--)
        ++b;
    ZXN_NEXTREG(0x43, 0x24);
    for (n = 4; n; --n) {
        ZXN_NEXTREGA(0x40, *p++);
        ZXN_NEXTREGA(0x41, *b++);
    }
}

static void window_on(void)
{
    r_bank = (PAGE_SKIES >> 1) + 2 * sky_of[level - 1];
    level_on = 1;
}

static void frame_make(void)
{
    if (!level_on) {
        window_wipe();
        window_on();
    }
    cam_x = man_x;
    cam_y = window_y();
    ++drift;
    map_draw();
    things_place(0);
}

/* The interrupt has come: the beam is below the window. */
static void frame_show(void)
{
    send();
    rotor_turn();
    water_step();
    ZXN_NEXTREGA(0x6B, set ? 0x90 : 0x80);
}

/* Black falls into the window from above, and pushes the picture out. */
static void shutter(void)
{
    uint8_t n = frames_of(33), i, y;
    uint8_t *p;

    if (!level_on) {
        window_wipe();
        wait50(33);
        return;
    }
    ZXN_WRITE_MMU1(PAGE_TMAP);
    for (y = 0; y != VIEW_H; ++y) {
        p = WIN_TO + (which ? 0x0A00 : 0) + 80 * ((T_ROW - VIEW_H + y) & 31);
        for (i = 40; i; --i) {
            *p++ = 0;                           /* the black character */
            *p++ = attr_now[0];
        }
    }
    for (i = 1; i <= n; ++i) {
        things_place((uint8_t)((uint16_t)i * WIN_H / n));
        frame_wait();
        send();
    }
    window_off();
}

void window_off(void)
{
    r_bank = 9;
    r_sky_x = r_sky_y = 0;
    level_on = 0;
    hide_all();
    copper_make();
    frame_wait();
    ZXN_NEXTREG(0x6B, 0x00);
    send();
}

/* --- a level ---------------------------------------------------------------*/

static void level_view(void)
{
    uint8_t n;
    const uint8_t *p;

    set = chars;
    attr_now = attr_all + ((uint16_t)set << 8);
    ZXN_WRITE_MMU0(PAGE_CELLS + set);
    ZXN_WRITE_MMU1(PAGE_TILES);
    memcpy(WIN_TO, WIN_FROM, 0x2000);
    ZXN_NEXTREG(0x43, 0x54);                    /* the colours of the sky */
    ZXN_NEXTREG(0x40, 144);
    p = sky_colours + 160 * sky_of[level - 1];
    for (n = 160; n; --n)
        ZXN_NEXTREGA(0x44, *p++);
    level_on = 0;
}

static void prepare(void)
{
    cells_make(0);
    cells_make(1);
    ZXN_NEXTREG(0x6B, 0x00);
    ZXN_NEXTREG(0x6C, 0x00);
    ZXN_NEXTREG(0x6E, 0x00);
    ZXN_NEXTREG(0x6F, 0x20);
    ZXN_NEXTREG(0x4C, 0x00);                    /* colour 0 of a tile is clear */
    ZXN_NEXTREG(0x4B, 0xE0);                    /* and of a sprite of 4 bits */
    ZXN_NEXTREG(0x2F, 0x00);
    ZXN_NEXTREG(0x1C, 0x0F);
    ZXN_NEXTREGA(0x1B, (32 + WIN_X) / 2);
    ZXN_NEXTREGA(0x1B, (uint8_t)((32 + WIN_X + WIN_W) / 2 - 1));
    ZXN_NEXTREGA(0x1B, 32 + WIN_Y);
    ZXN_NEXTREGA(0x1B, (uint8_t)(32 + WIN_Y + WIN_H - 1));
    ZXN_NEXTREGA(0x19, 0);
    ZXN_NEXTREGA(0x19, 255);
    ZXN_NEXTREGA(0x19, WIN_Y);
    ZXN_NEXTREGA(0x19, WIN_Y + WIN_H - 1);
    ZXN_WRITE_MMU1(PAGE_TMAP);
    memset(WIN_TO, 0, 0x1400);
    sprites_make();
    hide_all();
    r_bank = 9;
    copper_make();
    sp_copper_mode(SP_COPPER_STOP);
    sp_copper_load(0, list, 9);
    sp_copper_mode(SP_COPPER_FRAME);
    panel_start();
}

/* The sides of the panel are there only with the panel. */
void sides(uint8_t on)
{
    frame_wait();
    send();
    /* order: sprites, then the tilemap, then Layer 2. Sprite 0 is in front */
    ZXN_NEXTREGA(0x15, on ? 0x40 | 0x08 | 0x01 : 0x40 | 0x08);
}

void *view_entry(void *arg)
{
    view_t *v = arg;

    switch (v->what) {
    case V_PREPARE: prepare(); break;
    case V_LEVEL:   level_view(); break;
    case V_MAKE:    frame_make(); break;
    case V_SHOW:    frame_show(); break;
    case V_SHUTTER: shutter(); break;
    default:        panel_entry(v);
    }
    return 0;
}
