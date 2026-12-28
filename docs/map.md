# The map of the original

Action Force, Virgin Games, 1987, by the Gang of Five, on a +3 disk: `Action Force.dsk`, 194560 bytes. Addresses are hexadecimal, and are those of the game when it runs. `tools/map/items.py` has each item with its place in the file and writes `map.json`. `check.py` decodes them all.

## The disk

An extended image with 40 tracks. Track 0 has the protection: a sector 79 with a CRC error. Tracks 1 and 2 have a +3DOS directory, a short BASIC program and a Speedlock loader of 6K, which decodes itself in several steps. From track 3 on, the loader reads sectors of 512 bytes with a deleted mark. The data in them is plain.

Sector 9 of track 3 is a table with 4 bytes for each file: number, track, sector, and count of sectors.

| File | From | Sectors | Loaded at | Then |
|---|---|---|---|---|
| 1 | track 4, sector 1 | 14 | 4000 | the loading screen. The last 256 bytes mean nothing |
| 2 | track 5, sector 6 | 47 | 5E00 | moved up to 6200-BFFF |
| 3 | track 10, sector 8 | 32 | C000 | C000-FFFF |

The game starts at C000. It is a game for the 48K. Tracks 15 to 39 have a pattern of 00 and FF, and nothing reads them. `tools/map/orig.py` gives the memory, and the offset in the file of each byte.

## Memory

| Address | What |
|---|---|
| 6200-6EFF | buffers. The window is put together at 6300, 26 bytes to a line, with its colours at 6BF0 |
| 6F00 | letters: 46 of 8 x 16. A code less 37 is the number: 38 to 41 are 0 to 9, 41 on are A to Z, 5B is a stop, 5C an exclamation mark, 5D a space |
| 7200 | four faces of 40 x 64 side by side, in the order of a screen. 48 rows of them show. Colours at 7A00 |
| 7B00 | the running text of the menu, with a 0 at its end |
| 8200, 8B36 | the things and the screens of the levels |
| A000 | the man: 7 pictures of 24 x 24. A1F8: an AND mask for each. A3F0: 6 pictures of the splash |
| A800-ABD9 | the tune: its player, then its data from A9DD on |
| AE00, B700 | two sets of 256 characters of 8 x 8, each with 256 colours after it |
| C000-D3B6 | the code |
| D3B7-D417 | variables |
| D418, D43E | the turning name: 19 rows of it, and 21 pictures of 18 rows |
| D5B8 | 8 screens for each of 8 levels |
| D5F8-D782 | texts |
| D783 | the missiles of each level |
| DD28 | the chart: 5 lines of 3 letters, a 0 and a score. DD46 is the new name, DD49 the score |
| DD4B | the letters of the keyboard |
| DD69, DD9B, DDAD, DDB4 | cells that stop the man, that a shot destroys, of the jeep, and that kill |
| E2F8 | the panel as a screen, with its colours at FAF8. During a level the map is here |

AE00 to BFFF, and the letters, are plain bitmaps. The splash has no masks: the game takes whatever is 1F8 after it.

## A level

The map has 24 rows of 288 cells. A level fills 256 columns with 8 screens side by side. The rest of each row keeps bytes of the panel, and the jeep reads one of them.

A list, of things or of screens, is a row of entries that each start with their length in 2 bytes. An entry is found by stepping over those before it. Lengths of 0 are common.

- **A screen** is 3 bytes for each part: the number of a thing, then its place in the 32 x 24 cells (8 bits, and 2 more in bits 0 and 1 of the third byte). Bit 6 of the third byte takes the second set of characters. The last part decides for the level. With FF as the number, the second byte is another screen that is drawn here.
- **A thing** is a run of cell codes. 0 and a count n step over n cells. What goes past the last cell is left out.
- The screen buffer is never cleared, so a screen shows what the one before it had in cells that it does not fill.

Levels 1, 2 and 4 use the first set. The others use the second.

### Cells that do something

| Code | What |
|---|---|
| 01 | air |
| 29, 2A | ammunition and fuel, taken by touch |
| B6-B9 | an electric arc. Each pass it shows the next of the four |
| C0-C2, E0-E3 | the jeep |
| C6-CA | an explosion: one on in each pass, then air |
| CC, EC, CB | a missile. The flame changes to EB in every second pass |
| CD, ED | a white post, two cells high |
| CE, CF, D0 | targets with 5, 10 and 15 points |
| F2-F4 | a piece of the bridge |
| 6C-73 | water |

Cells move to their next character only when they are in the window.

## The pass

One pass of the original takes 6 interrupts of 50 a second, and 5 while the man turns. The enhancer does not have passes: it takes speeds and times from here, and runs in each frame. Interrupts pace it, and a loop of 256 turns before each key. The order of the work:

1. The keys, and the place of the man.
2. The jeep goes into the map. If it has made 253 steps, the level is over.
3. Fuel: one less in every eighth pass, from 255. At 32 the panel says that it is low. At 0 the life is over.
4. The missiles go into the map, and what was there is kept.
5. If the man is in something solid, he goes back to where he was and stops.
6. Water, and touch: girders, fuel, ammunition.
7. The window is drawn, and its cells move on.
8. The man is drawn. If he is in a cell that kills, the life is over.
9. The shots.
10. The picture shows. Then the missiles and the jeep leave the map, and move on.

### The man

The window is 26 x 11 cells. He is always in column 11 of it, and in row 0 to 6. Up and down move him to row 4, and then the window, until it is 13 rows down. Below that he moves again.

Left and right set him flying, and he flies on without a key. The first key against his flight stops him, the next one turns him. A turn has 4 pictures, one for each pass, and he stands still for it. At both ends of the level he turns by himself. While he turns nothing else is read.

He has two pictures for each side, used in turn. For what stops or kills him, his upper two rows count, and the middle cell of the third.

In row 6, down is the end: he drowns, with the splash in 5 passes.

### Shots

Ten at most, and 255 in a load. A shot starts beside him and moves one cell in each pass in the window, 13 to the right or 11 to the left. It goes with the window when that moves up or down, and not when it moves to the side.

| Hit | Points |
|---|---|
| CD, the top of a post | 10, and the cell under it goes too |
| CF | 10 |
| D0 | 15 |
| fuel, ammunition, an arc, CE and all other targets | 5 |
| the jeep | the life is over |

An arc loses only the cell that is hit.

### The jeep

It starts at the left, on row 18, and goes one cell in each pass. It stops when there is air under the ground in front of it (its fifth column, two rows down), or a post (ED) in front of it. It goes on 50 passes after that is cleared.

### The bridge

When the lowest row of the man's middle column is the middle of a piece of bridge (F3), he takes it. The place becomes air over water. With a piece, in row 5 and over three cells of air, he puts it down. Both happen only at every second touch.

### Missiles

A level has up to 6. Each has a way: places in the map, one for each pass, then a 0 and the count of bytes to go back. At the end it bursts, and starts again. Some start in the middle of their way. The game never puts them back to the start, so they go on from life to life.

A head of 11 bytes has 1, the address in its way, its three cells, 0, and room for the three cells that it covers.

## Lives, levels, chart

Four lives. After a lost life the level starts again. After level 8 comes level 1.

A score above the last of the chart goes in. An equal score takes the line of the one that is there, which is then gone.

## Controls

| Choice | Right | Left | Down | Up | Fire |
|---|---|---|---|---|---|
| 1 Kempston | port 1F: bit 0 | 1 | 2 | 3 | 4 |
| 2 Sinclair | 2 | 1 | 3 | 4 | 5 |
| 3 keyboard | P | I | A | 1 | the lowest row, or SPACE to B |
| 4 cursor | 8 | 5 | 6 | 7 | 0 |

ENTER holds the game and starts it again. SYMBOL SHIFT and SPACE leave it. With the keyboard, opposite directions cancel only while fire is down.

## Sound

There is a tune after the title, and beeps. The speaker is bit 4 of port FE; the tune sets bit 3 too.

- **Rising beep** (CC6D): 256 half waves of 33 + 13 x n T-states, n from 256, then 1 to 255. The falling one (CC7A) has n from 256, then 255 to 1. A shot (CC87) has n from 35 to 1. The game stops for them.
- **After a life or level:** up, down, down, up. A letter of the name or a choice: up. Pause: down, down, then up, up.
- **The tune:** a loop of 124 T-states counts two voices down. A voice at its end gives a pulse of 5 + 14 x (note / 4) T-states more, and starts again with its note. The interrupt changes the notes, 50 times a second. The voices are at AA89 and A9E1, the drums at AB7A.

A byte of 9 or more is a note, and the next one its length in interrupts. Below 9 it is an order: 0 end, 1 sound on, 2 sound off, 3 call an address, 4 come back, 5 go to an address, 6 drums on, 7 drums off, 8 the address of the drums. For the drums, 0 is a hiss, 1 a hiss and a snare, 2 a kick, 3 go to an address, with the length after it. They take their noise from the ROM at 07D0.

## The title

The name turns in, then the chart shows for 250 interrupts with changing colours, then the first page again with the tune, until a key. In the menu a text of 8 x 16 letters runs in from the right at one pixel for each interrupt, and pushes the name out.
