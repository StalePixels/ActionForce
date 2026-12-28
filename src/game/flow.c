/* Main memory: the way through title, menu, levels, lives and the chart. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "rules/rules.h"
#include "game/game.h"
#include "game/pages.h"

#define row(high) ((uint8_t)~z80_inp((uint16_t)(high) << 8 | 0xFE))

/* Texts and tables of the original. */
#define T_PRESENT   0xD73F
#define T_CHOICES   0xD616
#define T_LEVEL     0xD679
#define T_HIGH      0xD6EC
#define T_INITIALS  0xD703
#define T_OVER      0xD71A
#define T_PAUSE     0xD736
#define T_NO_FUEL   0xD75B
#define T_JEEP      0xD768
#define T_SCROLL    0x7B00
#define CHART       0xDD28      /* 5 lines: 3 letters, 0, the score */
#define KEYS        0xDD4B

static const uint16_t chosen[4] = { 0xD680, 0xD69B, 0xD6B6, 0xD6D1 };
static const uint16_t choices[5] = { 0xD616, 0xD629, 0xD63C, 0xD64F, 0xD660 };

static void text(uint16_t a, uint8_t row_, uint8_t col)
{
    view(V_TEXT, a, col << 3, row_ << 3);
}

static uint16_t word_at(uint16_t a)
{
    return AT(a) | (uint16_t)AT(a + 1) << 8;
}

static void word_put(uint16_t a, uint16_t v)
{
    AT(a) = (uint8_t)v;
    AT(a + 1) = (uint8_t)(v >> 8);
}

/* --- the title -------------------------------------------------------------*/

static void page_present(void)
{
    view(V_PAGE, 0, 0, 0);
    text(T_PRESENT, 8, 3);
    wait50(35);
    view(V_LOGO, 0, 32, 96);
    if (!any_key())
        wait50(130);
}

static void page_chart(void)
{
    uint8_t n, i;
    uint16_t a = CHART;

    view(V_PAGE, 0, 0, 0);
    view(V_LOGO, 0, 40, 0);
    for (n = 0; n != 5; ++n, a += 6) {
        text(a, 4 + 3 * n, 10);
        for (i = 0; i != 6; ++i)
            view(V_CHAR, 0x5D, 104 + (i << 3), 32 + 24 * n);
        view(V_NUMBER, word_at(a + 4), 152, 32 + 24 * n);
    }
    wait50(65);
    for (n = 0; n != 250 && !any_key(); ++n) {
        wait50(1);
        view(V_CYCLE, n + 1, 0, 0);
    }
    view(V_CYCLE, 0, 0, 0);
    if (n == 250)
        wait50(65);
}

static void choice_show(void)
{
    uint8_t n;

    for (n = 0; n != 28; ++n)
        view(V_BLANK, 0, n << 3, 160);
    text(chosen[controls - 1], 20, 4);
}

static uint8_t scroll_char(uint16_t a)
{
    uint8_t c;

    ZXN_WRITE_MMU2(PAGE_LOW);
    c = *(uint8_t *)(a - ORIG_FIRST + 0x4000);
    tables_in();
    return c;
}

/* 5 starts the game, 1 to 4 choose how to play. */
static void menu(void)
{
    uint8_t n, k, was = 1;
    uint16_t at = T_SCROLL;

    view(V_PAGE, 0, 0, 0);
    view(V_LOGO, 0, 40, 0);
    for (n = 0; n != 5; ++n)
        text(choices[n], 4 + 3 * n, 8);
    choice_show();
    for (;;) {
        k = scroll_char(at++);
        if (!k) {
            /* the text runs on for ever */
            at = T_SCROLL;
            continue;
        }
        view(V_SCROLL, k, 0, 0);
        for (n = 8; n; --n) {
            view(V_SCROLL, 0xFFFF, 0, 0);
            wait50(1);
        }
        k = row(0xF7) & 0x1F;
        if (!k) {
            was = 0;
            continue;
        }
        if (was)
            continue;
        was = 1;
        sound_up();
        if (k & 0x10)
            return;
        for (n = 1; !(k & 1); ++n)
            k >>= 1;
        controls = n;
        choice_show();
    }
}

/* --- the end of a game -----------------------------------------------------*/

/* A letter from the keyboard, when it is up again. */
static uint8_t letter(void)
{
    static const uint8_t rows[6] = { 0x7F, 0xBF, 0xDF, 0xFB, 0xFD, 0xFE };
    uint8_t n, v, i, c;

    for (;;)
        for (n = 0; n != 6; ++n)
            for (v = row(rows[n]), i = 0; i != 5; ++i, v >>= 1)
                if (v & 1) {
                    c = AT(KEYS + 5 * n + i);
                    if (c)
                        return c;
                }
}

static void chart_enter(void)
{
    uint8_t n, i, name[3];
    uint16_t a;

    if (word_at(CHART + 28) >= score)
        return;
    for (n = 5; n; --n) {
        sound_down();
        sound_up();
    }
    view(V_SHUTTER, 0, 0, 0);
    text(T_HIGH, 7, 5);
    text(T_INITIALS, 10, 5);
    for (n = 0; n != 3; ++n)
        view(V_CHAR, 0x5B, 112 + (n << 3), 104);
    for (n = 0; n != 3; ++n) {
        name[n] = letter();
        view(V_BLANK, 0, 112 + (n << 3), 104);
        view(V_CHAR, name[n], 112 + (n << 3), 104);
        sound_up();
        while (any_key())
            ;
    }
    sound_down();
    /* An equal score takes the line of the other. */
    a = CHART + 24;
    for (n = 4; n; --n) {
        uint16_t up = a - 6, s = word_at(up + 4);

        if (s > score)
            break;
        if (s < score)
            for (i = 0; i != 6; ++i)
                AT(a + i) = AT(up + i);
        a = up;
        if (s == score)
            break;
    }
    for (i = 0; i != 3; ++i)
        AT(a + i) = name[i];
    word_put(a + 4, score);
}

static void game_over(void)
{
    view(V_SHUTTER, 0, 0, 0);
    text(T_OVER, 10, 12);
    wait50(130);
    chart_enter();
}

/* --- the game --------------------------------------------------------------*/

static void level_show(void)
{
    text(T_LEVEL, 10, 16);
    view(V_CHAR, level + 0x37, 176, 80);
    view(V_FACE, 0, 0, 0);
    wait50(65);
    wait50(65);
    wait50(65);
    rules(R_LEVEL, 0);
    view(V_LEVEL, 0, 0, 0);
    score_new();
}

static void pause(void)
{
    if (!(row(0xBF) & 1))
        return;
    sound_down();
    sound_down();
    view(V_NOTICE, T_PAUSE, 0, 0);
    while (!(row(0xBF) & 1))
        ;
    sound_up();
    sound_up();
    if (low)
        view(V_NOTICE, 0xD724, 0, 0);
    else
        view(V_SCORE, 0, 0, 0);
}

/* A level until its end. 0: the player has left the game. */
static uint8_t level_play(void)
{
    uint8_t r;

    for (;;) {
        r = play();
        switch (r) {
        case GO_ON:
            break;
        case NO_FUEL:
        case JEEP_LOST:
            view(V_SHUTTER, 0, 0, 0);
            if (r == NO_FUEL)
                text(T_NO_FUEL, 10, 10);
            else
                text(T_JEEP, 10, 3);
            wait50(130);
            rules(R_LOST, 0);
            return 1;
        case CRASHED:
            view(V_SHUTTER, 0, 0, 0);
            rules(R_LOST, 0);
            return 1;
        case DROWNED:
            wait50(65);
            rules(R_LOST, 0);
            return 1;
        default:
            return 1;
        }
        if ((row(0x7F) & 3) == 3)               /* SYMBOL SHIFT and SPACE */
            return 0;
        pause();
    }
}

static void game(void)
{
    rules(R_GAME, 0);
    view(V_PANEL, 0, 0, 0);
    view(V_SCORE, 0, 0, 0);
    view(V_LIVES, 0, 0, 0);
    wait50(33);
    for (;;) {
        level_show();
        if (!level_play()) {
            view(V_SHUTTER, 0, 0, 0);
            return;
        }
        sound_up();
        sound_down();
        sound_down();
        sound_up();
        if (!rules(R_NEXT, 0)) {
            view(V_LIVES, 0, 0, 0);
            view(V_SHUTTER, 0, 0, 0);
            game_over();
            return;
        }
        view(V_LIVES, 0, 0, 0);
        view(V_SHUTTER, 0, 0, 0);
    }
}

void flow_run(void)
{
    for (;;) {
        page_present();
        page_chart();
        page_present();
        tune_play();
        menu();
        game();
    }
}
