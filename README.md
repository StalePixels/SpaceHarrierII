# Space Harrier II Enhancer

A mod of the Spectrum game Space Harrier II, by Teque and Grandslam, for the ZX Spectrum Next, with 256-colour pictures, hardware sprites and a full frame rate. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE). It needs a Next with 2 MB of RAM.

The game reads its graphics, stages, texts, tunes and voices from the original +3 disk. The first run downloads the two disk images through the Next's WiFi and saves them beside the NEX, as `Space Harrier 2 - Side A.dsk` and `Space Harrier 2 - Side B.dsk`. Later runs need no network. You can also put the files there yourself. The program checks their size and CRC32 at each start, and never writes over a file that is on the card.

## Controls

On the title, S starts and C shows the controls. There, 1 to 4 choose what you play with, 5 turns up and down round, 6 switches the tunes on or off, and 0 goes back.

| | 1 Keyboard | 2 Kempston | 3 Sinclair 1 | 4 Sinclair 2 |
|---|---|---|---|---|
| Left, right | Z, X | left, right | 6, 7 | 1, 2 |
| Up, down | O, K | up, down | 9, 8 | 4, 3 |
| Fire | SPACE | fire | 0 | 5 |

Left and right turn to one of the 12 stages, and fire starts there. In play, P pauses, and Q goes back to the title. R, P or fire ends a pause.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/SpaceHarrierII.nex
make release    build/release/SpaceHarrierII.nex
```

The build does not need the original disk images. The tools for the pictures and the map do, in `original/`, which git ignores.

[AGENTS.md](AGENTS.md) explains how the program works, [docs/map.md](docs/map.md) what is on the original disks and how the original plays, and [test/README.md](test/README.md) the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
