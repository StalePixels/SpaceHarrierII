# Tests

| What | Needs | Checks |
|---|---|---|
| `test/reference/all.sh [SEED]` | clang, the two disk images | the rules against the original. `original_z80.c` runs the original's own code on a small +3, `rules.c` runs `src/rules`, both with the same random keys, in every stage and against every boss. The state of every pass must be the same |
| `build/reference/tunes SIDE_A` | the same; build it from `reference/tunes.c` | the tune player against the original's driver: all AY registers in each frame |
| `test/run.sh boot` | Pinesy and its harness | the start-up: the loading screen on Layer 2 against `art/loading/screen.png` (`tools/masks.py png loading` makes it) |
| `test/run.sh first` | the same, and the internet | a player's first start, with only the NEX on the card: it downloads both disks and gets to the title. It runs at real speed, two and a half minutes |
| `test/pause.sh` | the same | the pause is silent, by a recording of the sound, and R, P and fire each end it |
| `test/menus.sh` | the same | the controls, the pause and quit |
| `test/replay.py STATE STAGE` | a tour with `SH2_STATE=1`, and `build/reference/rules` | the rules as the Next ran them against the same rules on the computer |
| `test/run.sh play` | the same | drives the program with `play.lua`: keys at times, snapshots, and its variables twice a second |

| `test/tour.sh SECONDS WHAT...` | the same | plays by itself with random keys, from a stage, a boss of the last round, or an ending. It says how many frames the pictures took, the most sprites, and what was lost |
| `test/same_tune.py AY ORIGINAL` | a tour with `SH2_AY=1`, and the output of `tunes SIDE_A 0` | the registers that the Next's AY got, against the original's tune |

`all.sh` and `run.sh` read these variables and name one that is missing:

- `SH2_ORIGINALS`: the folder with the two disk images.
- `SH2_RUNS`: a folder for the results.
- `PINESY_HARNESS`: the folder of pinesy-harness.
- `PINESY_HARNESS_IMAGES`: a folder for the clones of the SD card.
- `BUILD_TYPE`: `release`, or `debug`.

`play` also takes `SH2_PLAN`, `SH2_SNAPS` and `SH2_POKES`; the top of `play.lua` says how.
