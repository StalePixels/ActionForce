/* The way into the bank of the rules. */
#include "rules/rules.h"
#include "game/game.h"

void *rules_entry(void *arg)
{
    uint16_t v = (uint16_t)arg;
    uint8_t r = 0;

    switch ((uint8_t)v) {
    case R_START: rules_start(); break;
    case R_GAME:  game_new(); break;
    case R_LEVEL: level_make(); break;
    case R_FRAME: r = frame(v >> 8); break;
    case R_LOST:  life_lost(); break;
    default:      r = level_next();
    }
    return (void *)(uint16_t)r;
}
