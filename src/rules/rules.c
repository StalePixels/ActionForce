/* A frame of the game. docs/map.md has the original's numbers: speeds, distances,
 * points and times are those. */
#include <string.h>
#include "rules/rules.h"

#define T_WORDS   0xD783        /* for each level, the list of its missiles */

#define C_SKY     0x01
#define C_AMMO    0x29
#define C_FUEL    0x2A
#define C_BURST   0xC6          /* the first cell of an explosion */
#define C_GIRDER  0xF2          /* a piece of the bridge has three cells */
#define C_GIRDER2 0xF3
#define C_GIRDER3 0xF4
#define C_BARRIER 0xED
#define C_WATER   0x70

#define FULL_WAIT 1800          /* the jeep waits 6 seconds after its way is clear */
#define FUEL_WAIT 288           /* a unit of fuel */
#define TURN      72
#define HOLD      36            /* a key against the flight for longer than this turns him */
#define CELL_TIME 18            /* arcs and explosions go on */
#define SPLASH    30            /* a picture of the splash */

/* What a cell does, from the original's lists. */
#define SOLID  1
#define TARGET 2
#define DEADLY 4
static uint8_t kind_body[256];
/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form is the array alone. */
static uint8_t *const kind = kind_body;
static uint16_t row_body[MAP_H + 2];
static uint16_t *const row_of = row_body;

static uint8_t man_part_x, man_part_y;          /* ninths of a pixel */
static uint8_t jeep_part, jeep_looks;           /* it is new on a cell */
static uint16_t jeep_wait, fuel_wait;
static uint8_t held, fire_wait, cell_wait, splash_wait, shot_part, away;
static uint8_t sinking;         /* units that he goes down in the lowest place */

static uint16_t word_at(uint16_t a)
{
    return AT(a) | (uint16_t)AT(a + 1) << 8;
}

static void list_in(uint16_t a, uint8_t n, uint8_t bit)
{
    do
        kind[AT(a++)] |= bit;
    while (--n);
}

/* --- the start of things ---------------------------------------------------*/

static void missile_aim(missile_t *t)
{
    uint16_t from = word_at(t->at), to = word_at(t->at + 2);
    int16_t d;
    uint8_t y = 0;

    if (!to)
        to = from;                              /* the last place: it bursts here */
    d = to - from;
    t->dx = t->dy = 0;
    if (d < -1 && d >= -MAP_W - 1) {
        t->dy = -1;
        d += MAP_W;
    } else if (d > 1 && d <= MAP_W + 1) {
        t->dy = 1;
        d -= MAP_W;
    }
    if (d >= -1 && d <= 1)
        t->dx = (int8_t)d;
    else
        t->dy = 0;
    while (from >= MAP_W) {
        from -= MAP_W;
        ++y;
    }
    t->x = from << 3;
    t->y = (uint16_t)y << 3;
    t->time = 0;
}

void rules_start(void)
{
    uint8_t l, n = 0;
    uint16_t list, m;

    for (l = 0; l != MAP_H + 2; ++l)
        row_of[l] = l * MAP_W;
    list_in(0xDD69, 50, SOLID);
    list_in(0xDD9B, 18, TARGET);
    list_in(0xDDB4, 11, DEADLY);
    for (l = 0; l != 8; ++l) {
        list = word_at(T_WORDS + 2 * l);
        while ((m = word_at(list)) != 0) {
            missile[n].at = word_at(m + 1);
            missile_aim(missile + n);
            ++n;
            list += 2;
        }
    }
}

void game_new(void)
{
    level = 1;
    score = 0;
    lives = 4;
}

void man_start(void)
{
    memset(shots, 0, sizeof shots);
    man_x = man_y = 0;
    man_part_x = man_part_y = 0;
    flight = 0;
    facing_left = turning = drowning = held = fire_wait = 0;
    jeep_x = 0;
    jeep_part = 0;
    jeep_looks = 1;
    jeep_wait = 0;
    fuel_wait = 0;
    girder = 0;
    away = 1;
    sinking = 0;
    fuel = ammo = 255;
    low = 0;
}

/* --- where things are ------------------------------------------------------*/

/* The cells of a box, together: x and y are pixels of the level. */
static uint8_t cells_in(int16_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t c0 = (uint8_t)(x >> 3), n = (uint8_t)((x + w) >> 3) - c0 + 1, r = y >> 3, rows = ((y + h) >> 3) - r + 1, i, out = 0;
    const uint8_t *p = land + row_of[r] + c0, *q;

    for (; rows; --rows, p += MAP_W)
        for (i = n, q = p; i; --i)
            out |= kind[*q++];
    return out;
}

/* His shoulders and rotor, then his legs. */
static uint8_t man_cells(int16_t x, int16_t y)
{
    x += MAN_X;
    return cells_in(x + 3, (uint8_t)y + 2, 17, 13) | cells_in(x + 9, (uint8_t)y + 16, 5, 6);
}

static uint8_t apart(int16_t d, int8_t less, int8_t more)
{
    return d <= less || d >= more;
}

/* A thing of w x h pixels at x, y touches the man. */
static uint8_t man_meets(int16_t x, int16_t y, uint8_t w, uint8_t h)
{
    int16_t dx = x - man_x - MAN_X, dy = y - man_y;

    if (!apart(dx, 3 - w, 21) && !apart(dy, 2 - h, 16))
        return 1;
    return !apart(dx, 9 - w, 15) && !apart(dy, 16 - h, 23);
}

static uint8_t jeep_meets(void)
{
    return man_meets(jeep_x + 2, JEEP_Y + 2, 28, 14);
}

/* --- the man ---------------------------------------------------------------*/

/* One pixel. The jeep stops him too, but when it drives into him he can leave. */
static uint8_t man_moves(int8_t dx, int8_t dy)
{
    int16_t x = man_x, y = man_y;
    uint8_t was = jeep_meets();

    if (man_cells(x + dx, y + dy) & SOLID)
        return 0;
    man_x += dx;
    man_y += dy;
    if (!was && jeep_meets()) {
        man_x = x;
        man_y = y;
        return 0;
    }
    return 1;
}

static void turn(uint8_t left)
{
    held = 0;
    man_part_x = 0;
    flight = left ? -1 : 1;
    if (facing_left != left) {
        facing_left = left;
        turning = TURN;
    }
}

static void man_steers(uint8_t keys)
{
    uint8_t k = keys & (KEY_LEFT | KEY_RIGHT), left = k == KEY_LEFT;

    if (k != KEY_LEFT && k != KEY_RIGHT) {
        held = 0;
    } else if (!turning) {
        if (!flight) {
            /* the key that stopped him turns him when it stays down */
            if (!held || held > HOLD)
                turn(left);
            else
                held += units;
        } else if ((flight < 0) != left) {
            flight = 0;
            held = 1;
        }
    }

    if (turning)
        turning = turning > units ? turning - units : 0;
    else if (flight) {
        man_part_x += units << 1;
        while (man_part_x >= 9) {
            man_part_x -= 9;
            if (flight > 0 ? man_x >= 230 * 8 : !man_x) {
                turn(flight > 0);
                break;
            }
            if (!man_moves(flight, 0)) {
                flight = 0;
                break;
            }
        }
    }
    k = keys & (KEY_UP | KEY_DOWN);
    if (k == KEY_UP || k == KEY_DOWN) {
        man_part_y += units << 1;
        while (man_part_y >= 9) {
            man_part_y -= 9;
            if (k == KEY_UP) {
                if (man_y)
                    man_moves(0, -1);
            } else if (man_y < MAN_LOW)
                man_moves(0, 1);
        }
    }
    if (k != KEY_DOWN || man_y < MAN_LOW)
        sinking = 0;
    else if ((sinking += units) > PASS) {
        drowning = 1;
        splash_wait = 0;
    }
}

static void fire(void)
{
    uint8_t n;
    shot_t *s = shots;

    if (!ammo)
        return;
    --ammo;
    for (n = SHOTS; n; --n, ++s)
        if (!s->on) {
            s->on = 1;
            s->x = facing_left ? MAN_X - 8 : MAN_X + 20;
            s->y = (uint8_t)man_y + 9;
            s->right = !facing_left;
            shot_sound();
            return;
        }
}

/* 1 when a shot has hit the jeep. */
static uint8_t shots_move(void)
{
    uint8_t n, c, d = 0;
    uint8_t *p;
    int16_t x;
    shot_t *s = shots;

    shot_part += units << 1;
    while (shot_part >= 9) {
        shot_part -= 9;
        ++d;
    }
    for (n = SHOTS; n; --n, ++s) {
        if (!s->on)
            continue;
        if (s->right) {
            s->x += d;
            if (s->x >= VIEW_W * 8) {
                s->on = 0;
                continue;
            }
            x = man_x + s->x + 7;
        } else {
            if (s->x < d) {
                s->on = 0;
                continue;
            }
            s->x -= d;
            x = man_x + s->x;
        }
        if (s->y >= JEEP_Y && s->y < JEEP_Y + 16 && x >= jeep_x && x < jeep_x + (s->y < JEEP_Y + 8 ? 24 : 32))
            return 1;
        p = land + row_of[s->y >> 3] + (uint16_t)(x >> 3);
        c = *p;
        if (!(kind[c] & TARGET))
            continue;
        if (c == 0xCD) {
            p[MAP_W] = C_BURST;
            score += 10;
        } else if (c == 0xCF)
            score += 10;
        else if (c == 0xD0)
            score += 15;
        else
            score += 5;
        *p = C_BURST;
        s->on = 0;
        score_new();
    }
    return 0;
}

/* What his feet are at: cans, and the pieces of the bridge. */
static void touch(void)
{
    uint8_t *p = land + row_of[(uint8_t)(man_y + 20) >> 3] + (uint16_t)((man_x + MAN_X + 12) >> 3);

    if (*p == C_FUEL) {
        *p = C_SKY;
        fuel = 255;
        low = 0;
        score_new();
        return;
    }
    if (*p == C_AMMO) {
        *p = C_SKY;
        ammo = 255;
        return;
    }
    /* between two pieces of work with the bridge he goes up a little */
    if (man_y < 136)
        away = 1;
    if (!away)
        return;
    if (*p == C_GIRDER2 && !girder) {
        girder = 1;
        away = 0;
        p[-1] = p[0] = p[1] = C_SKY;
        p += MAP_W;
        p[-1] = p[1] = C_WATER;
        p[0] = C_WATER + 1;
    } else if (girder && man_y >= 144 && p[-1] == C_SKY && p[0] == C_SKY && p[1] == C_SKY) {
        girder = 0;
        away = 0;
        p[-1] = C_GIRDER;
        p[0] = C_GIRDER2;
        p[1] = C_GIRDER3;
        p += MAP_W;
        p[-1] = p[0] = p[1] = 0x74;
    }
}

/* --- what moves by itself --------------------------------------------------*/

static void cells_move(void)
{
    uint8_t *p = land + row_of[window_y() >> 3] + (uint16_t)(man_x >> 3);
    uint8_t x, y, c;

    cell_wait += units;
    if (cell_wait < CELL_TIME)
        return;
    cell_wait -= CELL_TIME;
    for (y = VIEW_H + 1; y; --y, p += MAP_W - VIEW_W - 1)
        for (x = VIEW_W + 1; x; --x, ++p) {
            c = *p;
            if (c < 0xB6 || c > 0xCA)
                continue;
            if (c < 0xBA)
                *p = c == 0xB9 ? 0xB6 : c + 1;
            else if (c == 0xCA)
                *p = C_SKY;
            else if (c > 0xC5)
                *p = c + 1;
        }
}

/* It looks at its way each time that it is on a cell. */
static void jeep_moves(void)
{
    const uint8_t *p;

    if (jeep_looks) {
        p = land + 18 * MAP_W + 4 + (uint16_t)(jeep_x >> 3);
        if (p[2 * MAP_W] == C_SKY || p[MAP_W] == C_BARRIER)
            jeep_wait = FULL_WAIT;
        if (jeep_wait) {
            jeep_wait = jeep_wait > units ? jeep_wait - units : 0;
            jeep_runs = 0;
            return;
        }
        jeep_looks = 0;
    }
    jeep_runs = 1;
    jeep_part += units << 1;
    while (jeep_part >= 9) {
        jeep_part -= 9;
        ++jeep_x;
        if (!(jeep_x & 7))
            jeep_looks = 1;
    }
}

static uint8_t missiles_move(void)
{
    uint8_t n, *p, r = 0;
    missile_t *t = missile + missile_first;

    for (n = missiles; n; --n, ++t) {
        t->time += units;
        if (t->time >= PASS) {
            t->time -= PASS;
            if (!word_at(t->at + 2)) {
                /* the end of its way: it bursts, and starts again */
                p = land + word_at(t->at);
                p[0] = p[MAP_W] = p[2 * MAP_W] = C_BURST;
                t->at += 4;
                t->at -= word_at(t->at);
            } else
                t->at += 2;
            r = t->time;
            missile_aim(t);
            t->time = r;
        }
    }
    r = 0;
    for (n = missiles, t = missile + missile_first; n; --n, ++t)
        if (man_meets(missile_x(t) + 1, missile_y(t), 6, 22))
            r = 1;
    return r;
}

/* --- a frame ---------------------------------------------------------------*/

uint8_t frame(uint8_t keys)
{
    uint8_t hit;

    if (drowning) {
        splash_wait += units;
        if (splash_wait >= SPLASH) {
            splash_wait -= SPLASH;
            if (++drowning == 7) {
                drowning = 6;
                return DROWNED;
            }
        }
    } else {
        man_steers(keys);
        if (fire_wait)
            fire_wait = fire_wait > units ? fire_wait - units : 0;
        if (!(keys & KEY_FIRE))
            fire_wait = 0;
        else if (!fire_wait && !drowning) {
            fire();
            fire_wait = PASS;
        }
        touch();
        fuel_wait += units;
        if (fuel_wait >= FUEL_WAIT) {
            fuel_wait -= FUEL_WAIT;
            if (!--fuel)
                return NO_FUEL;
            if (fuel == 32)
                low = 1;
        }
    }
    jeep_moves();
    if (jeep_x >= 253 * 8)
        return ARRIVED;
    cells_move();
    hit = missiles_move();
    if (shots_move())
        return JEEP_LOST;
    if (!drowning && (hit || man_cells(man_x, man_y) & DEADLY))
        return CRASHED;
    return GO_ON;
}

void life_lost(void)
{
    --level;
    --lives;
}

uint8_t level_next(void)
{
    if (level == 8)
        level = 0;
    ++level;
    return lives;
}
