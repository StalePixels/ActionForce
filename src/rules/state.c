/* The state of the rules, and what the picture asks of them. In main memory, because
 * the bank of the picture cannot call the bank of the rules. */
#include "rules/rules.h"

uint8_t units = 6;
int16_t man_x, man_y;
int8_t flight;
uint8_t facing_left, turning, drowning;
uint8_t fuel, ammo, low, girder;
int16_t jeep_x;
uint8_t jeep_runs;
uint8_t level, lives, chars;
uint16_t score;
uint8_t missiles, missile_first;
shot_t shots[SHOTS];
missile_t missile[MISSILES];

uint8_t window_y(void)
{
    if (man_y <= 32)
        return 0;
    return man_y >= 136 ? 104 : (uint8_t)man_y - 32;
}

int16_t missile_x(const missile_t *t)
{
    uint8_t d = (uint8_t)((t->time << 1) / 9);

    return t->dx ? t->dx > 0 ? t->x + d : t->x - d : t->x;
}

int16_t missile_y(const missile_t *t)
{
    uint8_t d = (uint8_t)((t->time << 1) / 9);

    return t->dy ? t->dy > 0 ? t->y + d : t->y - d : t->y;
}
