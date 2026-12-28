/* The game's 8K pages and 16K banks. src/spooge.h has those of the start-up, and
 * gfx/pictures.json gives out the original's memory and the pictures:
 *
 * 48 to 52  region `game`: the original's memory from 0x6200
 * 53 to 66  group `game`: the finished pictures
 *
 * What is in neither list is free. All of it is below 96, so the game runs on a
 * Next with 1 MB. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16      /* pages 32, 33 */
#define BANK_VIEW       17      /* pages 34, 35 */
#define PAGE_L2         18      /* 18 to 23, bank 9: the panel and the texts */
#define PAGE_MAP        24      /* the map of the level, at 0x6000 during the game */
#define PAGE_CELLS      25      /* 25, 26: the characters of both sets as tiles */
#define PAGE_SKIES      68      /* 68 to 91: 6 skies of 4 pages */
#define SKY_COUNT       6
#define PAGE_TMAP       10      /* the tilemaps are in the first 6K of bank 5 */
#define PAGE_TILES      11      /* and the tiles in its second half */

/* The original's memory in the region. */
#define ORIG_FIRST      0x6200
#define PAGE_TABLES     (48 + ((0xC200 - ORIG_FIRST) >> 13))    /* 0xC200 to 0xE1FF */
#define PAGE_SCREENS    (48 + ((0x8200 - ORIG_FIRST) >> 13))    /* 0x8200 to 0xA1FF */
#define PAGE_LOW        48                                      /* 0x6200 to 0x81FF */

/* Where other pages come in: 8K each. The program needs no ROM after the load,
 * but for the drums of the tune. */
#define WIN_FROM        ((uint8_t *)0x0000)     /* MMU0 */
#define WIN_TO          ((uint8_t *)0x2000)     /* MMU1 */

#endif
