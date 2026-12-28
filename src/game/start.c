/* Main memory: from the end of the start-up to the start of the game. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "file/file.h"
#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "game/game.h"
#include "game/pages.h"
#include "view/view.h"
#include "spooge.h"

#define SKY_PIXELS 32768UL
#define SKY_BYTES  ((SKY_PIXELS + 160) * SKY_COUNT)     /* data/skies.bin */

void frame_isr(void);
static uint8_t vectors[63];             /* 32-byte aligned, inside this */

/* data/skies.bin is in the NEX, before the masks. */
static void skies_load(void)
{
    uint8_t n;

    sp_nex_data_seek(0 - SKY_BYTES);
    for (n = 0; n != 4 * SKY_COUNT; ++n) {
        ZXN_WRITE_MMU3(PAGE_SKIES + n);
        sp_nex_data_read((void *)0x6000, 0x2000);
    }
    ZXN_WRITE_MMU3(11);
    sp_nex_data_read(sky_colours, 160 * SKY_COUNT);
}

void game_load(void)
{
    uint8_t n, *v = (uint8_t *)(((uint16_t)vectors + 31) & 0xFFE0);

    load_group(GROUP_GAME);
    skies_load();
    load_palette(SET_CELLS0, RPC_SELECT_TILEMAP_PALETTE_0);
    load_palette(SET_CELLS1, RPC_SELECT_TILEMAP_PALETTE_1);
    load_palette(SET_PANEL, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_LETTERS, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_FACES, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_FIGURES, RPC_SELECT_SPRITES_PALETTE_0);

    /* the loading screen stays for a moment, or until a key */
    sixty = sp_video_is_60hz();
    units = sixty ? 5 : 6;
    for (n = 150; n && !any_key(); --n)
        sp_frame_wait(1);

    /* No more file calls: the original's tables, the map and the windows take the
     * place of the ROM and the system variables. */
    ZXN_WRITE_MMU3(PAGE_MAP);
    ZXN_WRITE_MMU2(PAGE_LOW + 4);               /* the original has the panel where the map is */
    {
        /* 0xE2F8 is at 0x00F8 of this page */
        memcpy(land, (void *)0x40F8, MAP_SIZE);
    }
    memset((void *)0x7B00, 0, 0x0500);
    tables_in();

    sp_irq_im2_on(v, 0);
    intrinsic_di();
    *(uint16_t *)(v + 22) = (uint16_t)frame_isr;
    intrinsic_ei();

    rules(R_START, 0);
    view(V_PREPARE, 0, 0, 0);
}
