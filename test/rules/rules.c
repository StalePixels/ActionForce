/* The rules in pixels against the numbers of the original in docs/map.md, at 50 and at 60 Hz:
 * rules MEMORY. Then a long game with keys by chance, to find what leaves the level. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

uint8_t land[MAP_SIZE], orig[65536];
static int sounds, failed;
void shot_sound(void) { ++sounds; }
void score_new(void) { }

static void is(const char *what, double got, double want, double off)
{
    int ok = got >= want - off && got <= want + off;
    printf("  %-44s %8.2f, the original %8.2f%s\n", what, got, want, ok ? "" : "   WRONG");
    failed |= !ok;
}
static void sky(void) { memset(land, 1, MAP_SIZE); missiles = 0; }
static void ground(void) { int x; for (x = 0; x < 288; ++x) land[20 * 288 + x] = 0x63; }
static void begin(int l) { memcpy(land, orig + 0xE2F8, MAP_SIZE); game_new(); level = l; level_make(); }

static void numbers(int hertz)
{
    int n, i, a, l;
    units = 300 / hertz;
    printf("%d Hz\n", hertz);
    begin(1); sky(); ground();
    a = man_x; for (n = 0; n < 2 * hertz; ++n) frame(KEY_RIGHT);
    is("flight, pixels a second", (man_x - a) / 2.0, 8 / .12, 1);
    a = man_y; for (n = 0; n < hertz; ++n) frame(KEY_DOWN);
    is("down, pixels a second", man_y - a, 8 / .12, 1);
    begin(1); sky(); ground();
    for (n = 0; jeep_x < 80 * 8; ++n) frame(0);
    is("the jeep, seconds for 80 cells", (double)n / hertz, 80 * .12, .05);
    begin(1); sky(); ground();
    for (n = 0; fuel > 235; ++n) frame(0);
    is("fuel, seconds for 20", (double)n / hertz, 20 * 8 * .12, .05);
    begin(1); sky(); ground(); frame(KEY_FIRE); a = shots[0].x;
    for (n = 0; n < hertz; ++n) frame(0);
    is("a shot, pixels a second in the window", shots[0].x - a, 8 / .12, 1);
    begin(1); sky(); man_y = 144; for (n = 0; !drowning; ++n) frame(KEY_DOWN);
    is("from the bridge to the water, seconds down", (double)n / hertz, 2 * .12, .03);
    begin(1); sky(); ground(); sounds = 0;
    for (n = 0; n < hertz; ++n) frame(KEY_FIRE);
    is("shots a second, fire held", sounds, 1 / .12, 1);
    begin(1); sky(); ground(); land[20 * 288 + 14] = 1;
    for (n = 0; jeep_runs || !n; ++n) frame(0);
    is("the jeep stops before a gap, at cell", jeep_x / 8.0, 10, 0);
    land[20 * 288 + 14] = 0x63;
    for (n = 0; !jeep_runs; ++n) frame(0);
    is("and goes on after seconds", (double)n / hertz, 50 * .12, .15);
    {   /* points, by the code of what is hit */
        static const int hit[][2] = { { 0xCD, 10 }, { 0xCF, 10 }, { 0xD0, 15 }, { 0xCE, 5 }, { 0x2A, 5 }, { 0xB7, 5 } };
        for (i = 0; i < 6; ++i) {
            char t[40];
            begin(1); sky(); ground(); man_y = 40; land[6 * 288 + 20] = hit[i][0];
            frame(KEY_FIRE); for (n = 0; n < hertz; ++n) frame(0);
            snprintf(t, sizeof t, "points for cell %02X", hit[i][0]);
            is(t, score, hit[i][1], 0);
        }
    }
    for (l = 1; l <= 8; ++l) {
        /* the end of each real level */
        begin(l); missiles = 0; jeep_x = 249 * 8;
        for (n = 0, a = 0; a != ARRIVED && n < 20 * hertz; ++n) a = frame(0);
        { char t[40]; snprintf(t, sizeof t, "level %d ends, seconds for 4 cells", l); is(t, (double)n / hertz, 4 * .12, .05); }
        begin(l);
        for (i = 0; i < missiles; ++i) {
            missile_t *t = missile + missile_first + i;
            int passes = 0, from; uint16_t end = t->at;
            while (orig[end + 2] | orig[end + 3]) end += 2;
            passes = (orig[end + 4] | orig[end + 5] << 8) / 2 - 1;      /* places of a whole way */
            from = t->at = end + 4 - (orig[end + 4] | orig[end + 5] << 8); t->time = 0;
            memset(land, 1, MAP_SIZE);
            for (n = 0; n == 0 || t->at == from || n < 10; ++n) { man_x = 0; man_y = 0; frame(0); fuel = 255; jeep_x = 0; }
            for (; t->at != from; ++n) { frame(0); fuel = 255; jeep_x = 0; }
            if (i == 0) { char s[40]; snprintf(s, sizeof s, "level %d, a missile's way, seconds", l); is(s, (double)n / hertz, passes * .12, .05); }
        }
    }
}

static void chance(int turns)
{
    static const uint8_t dirs[9] = { 0, 1, 2, 4, 8, 9, 10, 5, 6 };
    int n, hold = 0, ends[6] = { 0 }, r, girders = 0, had = 0; uint8_t k = 0;
    begin(1);
    for (n = 0; n < turns; ++n) {
        if (!hold--) { hold = rand() % 60; k = dirs[rand() % 9]; if (rand() % 4 == 0) k |= 16; }
        r = frame(k);
        if (girder != had) ++girders, had = girder;
        if (rand() % 3000 == 0) { man_x = rand() % 1840; man_y = rand() % 145; }
        if (rand() % 3000 == 0) jeep_x = 250 * 8;
        if (man_x < 0 || man_x > 1840 || man_y < 0 || man_y > MAN_LOW || jeep_x > 253 * 8 + 1) { printf("  out of the level: %d %d, jeep %d\n", man_x, man_y, jeep_x); failed = 1; return; }
        if (r) { ++ends[r]; if (r != ARRIVED) life_lost(); lives = 4; level_next(); level_make(); had = 0; }
    }
    printf("%d frames by chance: no fuel %d, crashed %d, jeep lost %d, drowned %d, arrived %d, bridge pieces moved %d\n",
        n, ends[1], ends[2], ends[3], ends[4], ends[5], girders);
}

int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb");
    if (c < 2 || !f || fread(orig, 1, 65536, f) != 65536) return 2;
    memcpy(land, orig + 0xE2F8, MAP_SIZE);
    rules_start();
    numbers(50);
    numbers(60);
    srand(1);
    chance(3000000);
    printf(failed ? "WRONG\n" : "all right\n");
    return failed;
}
