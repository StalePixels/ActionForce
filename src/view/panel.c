/* The panel, the title pages and the texts, on Layer 2, bank 9. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "rules/rules.h"
#include "game/game.h"
#include "game/pages.h"
#include "view/view.h"
#include "spooge.h"

#define SCORE_X 160
#define SCORE_Y 7
#define LETTERS 80              /* the letters have palette indexes 80 to 93 */
#define LETTER_COLOURS 14

static uint8_t panel_page;      /* the finished panel, 6 pages */
static uint8_t font_page;
static uint16_t font_at;
static uint8_t ground;          /* the colour of an empty page */
static uint8_t with_panel;      /* the panel is behind the texts */
static uint8_t scroll_glyph, scroll_x;

static void row_in(uint8_t y)
{
    ZXN_WRITE_MMU0(panel_page + (y >> 5));
    ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
}

#define ROW(y, x) ((uint16_t)((y) & 31) << 8 | (x))

/* What is behind the texts. */
static void restore(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    for (; h; --h, ++y) {
        row_in(y);
        if (with_panel)
            memcpy(WIN_TO + ROW(y, x), WIN_FROM + ROW(y, x), w);
        else
            memset(WIN_TO + ROW(y, x), ground, w);
    }
}

void window_wipe(void)
{
    restore(24, 40, 208, 88);
}

static void glyph(uint8_t n, uint8_t x, uint8_t y)
{
    const uint8_t *p;
    uint8_t *q;
    uint8_t h, w;

    if (n >= 46)                /* the code of a space is behind the font */
        return;
    if (n == 38)
        return;
    ZXN_WRITE_MMU0(font_page);
    p = WIN_FROM + font_at + ((uint16_t)n << 7);
    for (h = 16; h; --h, ++y) {
        ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
        q = WIN_TO + ROW(y, x);
        for (w = 8; w; --w, ++p, ++q)
            if (*p != PIC_TRANSPARENT)
                *q = *p;
    }
}

static void text(uint16_t a, uint8_t x, uint8_t y)
{
    uint8_t c;

    for (; (c = AT(a)) != 0; ++a, x += 8)
        glyph(c - 0x37, x, y);
}

static void number(uint16_t v, uint8_t x, uint8_t y)
{
    static const uint16_t tens[5] = { 10000, 1000, 100, 10, 1 };
    uint8_t i, d;

    for (i = 0; i != 5; ++i, x += 8) {
        for (d = 0; v >= tens[i]; ++d)
            v -= tens[i];
        glyph(d, x, y);
    }
}

static void score_draw(void)
{
    uint8_t n;

    restore(SCORE_X, SCORE_Y, 64, 16);
    for (n = 0; n != 24; n += 8)
        glyph(0, (uint8_t)(SCORE_X + n), SCORE_Y);
    number(score, (uint8_t)(SCORE_X + 24), SCORE_Y);
}

/* A round of ammunition for each life. The last ones go first. */
static void lives_draw(void)
{
    uint8_t n, y;

    restore(112, 0, 32, 24);
    for (n = lives; n < 4; ++n)
        for (y = 3; y != 24; ++y) {
            row_in(y);
            memset(WIN_TO + ROW(y, 112 + (n << 3)), 0, 8);
        }
}

/* The panel comes in as in the original: every seventh piece of 8 pixels. */
static void panel_in(void)
{
    uint16_t at = 0, n;
    uint8_t part;

    sides(0);
    with_panel = 1;
    for (n = 0; n != 6144; ++n) {
        /* the pieces of a row are 32, and there are 192 rows */
        part = (uint8_t)(at >> 10);
        ZXN_WRITE_MMU0(panel_page + part);
        ZXN_WRITE_MMU1(PAGE_L2 + part);
        memcpy(WIN_TO + ((at & 0x3FF) << 3), WIN_FROM + ((at & 0x3FF) << 3), 8);
        at += 7;
        if (at >= 6144)
            at -= 6144;
        if (!(n & 0x1FF))
            intrinsic_halt();
    }
    sides(1);
}

static void page_clear(void)
{
    uint8_t n;

    window_off();
    sides(0);
    with_panel = 0;
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU1(PAGE_L2 + n);
        memset(WIN_TO, ground, 0x2000);
    }
}

/* The name of the game turns in: 21 pictures of 18 rows, each a row of the name
 * on the panel. The original's tables say which. */
static void logo(uint8_t x, uint8_t y)
{
    static uint8_t rows_body[18 * 192];
    uint8_t *const rows = rows_body;            /* WORKAROUND(z88dk #3217): the array alone, which warns in a bank */
    uint16_t step = 0xD43E, a;
    uint8_t n, r, k, from, i, page;

    for (r = 0; r != 18; ++r) {
        a = AT(0xD418 + 2 * r) | (uint16_t)AT(0xD419 + 2 * r) << 8;
        a -= 0xE2F8;
        from = (uint8_t)(a >> 5 & 0xC0) | (uint8_t)(a >> 2 & 0x38) | (uint8_t)(a >> 8 & 7);
        ZXN_WRITE_MMU0(panel_page + (from >> 5));
        memcpy(rows + 192 * r, WIN_FROM + ROW(from, 32), 192);
    }
    for (n = 0; n != 21; ++n) {
        for (r = 0; r != 18; ++r) {
            i = y + r;
            page = PAGE_L2 + (i >> 5);
            ZXN_WRITE_MMU1(page);
            k = AT(step++);
            if (k < 18)
                memcpy(WIN_TO + ROW(i, x), rows + 192 * k, 192);
            else
                memset(WIN_TO + ROW(i, x), ground, 192);
        }
        wait50(2);
    }
}

static void face(void)
{
    pic_t p;
    uint8_t y, x = 40 * ((level - 1) & 3);

    pic_get(PIC_FACES_ALL, &p);
    for (y = 0; y != 48; ++y) {
        ZXN_WRITE_MMU0(p.page + (y >> 5));
        ZXN_WRITE_MMU1(PAGE_L2 + ((64 + y) >> 5));
        memcpy(WIN_TO + ROW(64 + y, 64), WIN_FROM + ROW(y, x), 40);
    }
}

/* --- the colours of the letters --------------------------------------------*/

static uint8_t letter_colours[2 * LETTER_COLOURS];

static void letters_set(const uint8_t *p, uint8_t n, uint8_t of)
{
    uint8_t i;

    ZXN_NEXTREG(0x43, 0x54);
    ZXN_NEXTREG(0x40, LETTERS);
    for (i = LETTER_COLOURS; i; --i) {
        ZXN_NEXTREGA(0x44, p[2 * n]);
        ZXN_NEXTREGA(0x44, p[2 * n + 1]);
        if (++n == of)
            n = 0;
    }
}

/* All colours in turn, from row to row and from frame to frame. */
static void letters_cycle(uint8_t n)
{
    static const uint8_t round[2 * 24] = {
        0xE0, 0, 0xE4, 0, 0xEC, 0, 0xF4, 0, 0xF8, 0, 0xFC, 0, 0xDC, 0, 0xBC, 0, 0x9C, 0, 0x5C, 0, 0x3C, 0, 0x3D, 0,
        0x3E, 0, 0x3F, 1, 0x3B, 1, 0x33, 1, 0x2F, 1, 0x4F, 1, 0x6F, 1, 0x8F, 1, 0xAF, 1, 0xCB, 1, 0xEA, 0, 0xE5, 0 };

    if (n)
        letters_set(round, (n >> 1) % 24, 24);
    else
        letters_set(letter_colours, 0, LETTER_COLOURS);
}

/* --- the running text ------------------------------------------------------*/

static void scroll_step(void)
{
    uint8_t y;
    uint8_t *p;
    const uint8_t *g;

    ZXN_WRITE_MMU1(PAGE_L2);
    ZXN_WRITE_MMU0(font_page);
    g = WIN_FROM + font_at + ((uint16_t)scroll_glyph << 7) + scroll_x;
    for (y = 0, p = WIN_TO; y != 18; ++y, p += 256) {
        row_left(p);
        p[255] = ground;
        if (y < 16 && scroll_glyph < 46 && scroll_glyph != 38) {
            if (*g != PIC_TRANSPARENT)
                p[255] = *g;
            g += 8;
        }
    }
    scroll_x = (scroll_x + 1) & 7;
}

void panel_start(void)
{
    pic_t p;
    uint8_t n;

    pic_get(PIC_TEXT_FONT, &p);
    font_page = p.page;
    font_at = p.off;
    pic_get(PIC_PANEL_SCREEN, &p);
    panel_page = p.page;
    ZXN_WRITE_MMU0(panel_page + (144 >> 5));
    ground = WIN_FROM[ROW(144, 32)];
    page_clear();
    ZXN_NEXTREG(0x43, 0x54);                    /* the second palette of Layer 2 */
    for (n = 0; n != LETTER_COLOURS; ++n) {
        ZXN_NEXTREGA(0x40, LETTERS + n);
        letter_colours[2 * n] = ZXN_READ_REG(0x41);
        letter_colours[2 * n + 1] = ZXN_READ_REG(0x44) & 1;
    }
}

void panel_entry(view_t *v)
{
    switch (v->what) {
    case V_TEXT:   text(v->a, v->b, v->c); break;
    case V_CHAR:   glyph((uint8_t)v->a - 0x37, v->b, v->c); break;
    case V_NUMBER: number(v->a, v->b, v->c); break;
    case V_SCORE:  score_draw(); break;
    case V_NOTICE:
        restore(SCORE_X, SCORE_Y, 64, 16);
        text(v->a, SCORE_X, SCORE_Y);
        break;
    case V_LIVES:  lives_draw(); break;
    case V_PANEL:  panel_in(); break;
    case V_PAGE:   page_clear(); break;
    case V_LOGO:   logo(v->b, v->c); break;
    case V_FACE:   face(); break;
    case V_BLANK:  restore(v->b, v->c, 8, 16); break;
    case V_CYCLE:  letters_cycle((uint8_t)v->a); break;
    case V_SCROLL:
        if (v->a == 0xFFFF)
            scroll_step();
        else {
            scroll_glyph = (uint8_t)v->a - 0x37;
            scroll_x = 0;
        }
    }
}
