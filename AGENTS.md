# ActionForce

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/ActionForce.nex`. `make release` builds `build/release/ActionForce.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

It is an engine for the player's file, and not the original's code in C. Read `docs/map.md` first: it has the rules of the original.

| Path | Where | What |
|---|---|---|
| `src/game/start.c` | main memory | what is needed once: the pictures, the skies, the palettes, the interrupt |
| `src/game/flow.c` | main memory | title, menu, levels, lives, chart |
| `src/game/machine.c`, `sound.asm`, `tune.asm` | main memory | the time, the keys, the ways into the banks, the speaker |
| `src/game/pages.h` | | the pages of the game. All are below 96, so it runs on a Next with 1 MB |
| `src/rules/` | bank 16. `state.c` in main memory | the rules: `rules.c` a pass, `level.c` the map of a level |
| `src/view/` | bank 17 | `view.c` the window, `panel.c` the panel and the texts, `blit.asm` the inner loops |
| `data/skies.bin` | in the NEX, pages 68 to 91 | six skies, all our own. `tools/art/skies.py` writes it |
| `tools/map/` | | the map of the disk. `items.py` writes `map.json` and `gfx/pictures.json`: change the program, not the files |
| `tools/art/` | | the programs that paint. `all.sh` runs them all and makes the masks |

### The rules

`src/rules/` runs once for each frame of the display, and works in pixels. It changes the state and never draws, and calls only what `rules.h` lists. With `HOST` it compiles on a PC, for `test/rules/`.

The original has 8 steps a second and moves by cells. This does not: the keys, all movement, hits and touches are done in each frame. What stays from the original is in `docs/map.md`: speeds in pixels a second, distances, times, points, levels.

- Hits use boxes: his shoulders and rotor, and his legs (`man_cells`, `man_meets`). They cover the cells that count in the original when he stands on whole cells.
- `kind[]` says what a cell does: solid, target, deadly. It comes from the original's lists.
- Missiles and the jeep are not in the map. They have places of their own.

### Time

A unit is 1/300 second. A frame has 6 at 50 Hz and 5 at 60 Hz (`units`), and all movement and all waits count units. So the speed is the same on both, and each has a new place in each frame. Carry the rest of a division on: a part that is dropped at 60 Hz makes a thing slow.

`play()` in `machine.c` is a frame: the keys, the rules, then the picture in the buffers, then the interrupt, then the registers. When a frame came too late, the rules run once more for it.

### The picture

- The level is on the tilemap, 27 x 12 cells for a window of 26 x 11. Each frame writes the map that does not show, and the interrupt shows it with its scroll.
- A cell has 4 bits for each pixel, and a group of 15 colours for the whole cell. Colour 0 is clear, and the sky shows there. A painted cell must stay in one group.
- The sky is on Layer 2. The copper sets the bank and the scroll of Layer 2 for the rows of the window only. In the other rows Layer 2 is bank 9: the panel, and the texts. The sky moves at a quarter of the speed of the level.
- The man, the jeep, the missiles and the shots are sprites of 4 bits. The rotor turns by its palette: four colours go round in each frame.
- The two sides of the panel are sprites of 8 bits, in front of all others, because the sky is in their rows. The clip window of the sprites has the rows of the window.
- All sprite patterns are in pattern memory from the start.
- Water: eight characters are turned by a pixel in tile memory, the nearest the fastest.

### Memory windows

During the game MMU0 and MMU1 are windows for pages, MMU2 has the original's tables (`AT(a)`), and MMU3 the map (`land`). So there is no ROM, and no file call is possible after `game_load`. A function maps the window that it uses and does not put it back. `level_make` and the running text change MMU2 and put it back with `tables_in`. The interrupt uses no window.

### The sound

The game stops for a beep, at 3.5 MHz with interrupts off, as the original does. The tune has the processor for itself: the paths of its loop have the original's T-states, so count them after a change. It puts the ROM back in MMU0 for its drums.

### Colours

`tools/art/look.py` has the colours of the cells. The first palette of the tilemap is for the first set of characters, the second for the other. On Layer 2, 0 to 79 are the panel, 80 to 95 the letters, 96 to 143 the faces, 144 to 223 the sky. The sprites have the panel's 0 to 79, and groups 5 to 8 and 10. After a change run `tools/art/all.sh`.

### Where it is not the original

- The game runs in every frame, and not 8 times a second. Turns, arcs, explosions and water are faster.
- The clouds go on by themselves, and he sways a little where he hangs.
- A key against the flight stops him, and turns him when it stays down.
- After he takes or puts down a piece of the bridge, he goes up a little before he can do the next.
- The colours of the chart change at half the speed.
- Behind the levels are skies where the original has one colour.
