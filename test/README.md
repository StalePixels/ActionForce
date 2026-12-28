# Tests

They need Python 3, a C compiler and `original/Action Force.dsk`.

| Test | What it does | What it needs more |
|---|---|---|
| `rules/run.sh` | the rules on this computer: speeds, times and points against the numbers of the original, at 50 and 60 Hz, then a long game with keys by chance | |
| `next/stage.sh` | sets up a scene on the Next, saves pictures, and films the pixels of the screen. Its first lines and those of `stage.lua` say how | the harness, a build |
| `next/film.py` | reads a film: how far the level moves in each frame, and which frames show no new picture | |
| `sound/run.sh` | the notes of the tune in each frame beside the original's | the harness, a build, `SPECTRUM_ROMS` |
| `leaks.py` | looks for texts and bytes of the original in the NEX and in the files that git takes | the release |
| `../tools/map/check.py` | decodes the map of the original | Pillow |

These variables of the shell say where things are:

| Variable | What |
|---|---|
| `PINESY_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the copies of the SD card |
| `PINESY` | the Pinesy program, for the original on a Spectrum |
| `SPECTRUM_ROMS` | a ROM folder of MAME with the `spectrum` set |
| `FORCE_BUILD` | `release`, the default, or `debug` |
