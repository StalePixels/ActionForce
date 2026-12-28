# Action Force

Action Force, Virgin Games, 1987, on the ZX Spectrum Next. This is an enhancer: an engine that plays your own copy of the game, with 256-colour pictures, a sky that moves behind the level, and hardware sprites. The original moves 8 times a second. This runs 50 or 60 times: the keys, the scrolling and everything that moves. The levels, the points, the texts and the tune are those of the original.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="Five men fly past a low sun, under the name of the game"> <img src="docs/screenshots/coast.png" width="256" height="192" alt="A soldier with a rotor on his back flies over the jeep, towards two tanks on the coast"> <img src="docs/screenshots/pier.png" width="256" height="192" alt="He shoots along a pier at dusk, with electric arcs and a sign with a skull">

You need the original game as `Action Force.dsk`, the +3 disk. The program reads its levels, pictures, texts and tune from that file, and has none of them itself.

## Get the game

The game is on SPUN, the Next's package manager: [Action Force Enhancer](https://spun.nextbestnetwork.com/catalogue/mhan2u). On a Next with SPUN:

```
.spun get mhan2u
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/mhan2u/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/action_force](https://www.stalepixels.com/dev/spooge/action_force/).

## Play

Put `ActionForce.nex` in a folder on the SD card and start it from the NextZXOS Browser. If `Action Force.dsk` is not in the same folder, the program downloads it once, over WiFi.

A jeep drives through eight levels, and it does not look where it goes. You fly ahead of it and clear the way.

- White posts stop the jeep. Shoot the top of each one.
- Water stops it too. Fly low over a piece of bridge to take it. Go up a little, then hover low over the gap to put it down.
- Targets give 5, 10 or 15 points when you shoot them. Do not touch them.
- Missiles and electric arcs kill. A shot breaks an arc.
- Green cans are fuel, and yellow ones ammunition. Touch them, do not shoot them.
- Do not shoot the jeep, and stay out of the water.

You fly on without a key. The opposite direction stops you. Hold it to turn.

At the start, choose the controls:

| Key | Left | Right | Up | Down | Fire |
|---|---|---|---|---|---|
| 1 | joystick, as Kempston | | | | button |
| 2 | 1 | 2 | 4 | 3 | 5 |
| 3 | I | P | 1 | A | SPACE, or any key of the lowest row |
| 4 | 5 | 8 | 7 | 6 | 0 |
| 5 | start the game | | | | |

ENTER holds the game and starts it again. SYMBOL SHIFT and SPACE go back to the title.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/ActionForce.nex
make release    build/release/ActionForce.nex
```

The build does not need the original. The tools for the pictures and the tests do: put `Action Force.dsk` in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
