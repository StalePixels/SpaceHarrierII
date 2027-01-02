# Space Harrier II Enhancer

A mod for the ZX Spectrum Next of Grandslam's Spectrum game Space Harrier II. The engine is our own. It reads the player's two disk images as data, and XORs our masks over the pictures. It is in C for z88dk with zsdcc, on the framework at `lib/gitinit2gameshit` (the `sp_` functions) and on SPO/OGE, the start-up and the loads.

## Where to read

- `docs/map.md`: what is on the original disks, and the rules of the game.
- `src/game/windows.h`: every page of memory. `src/game/game.h`: the calls between the banks, and the images.
- `src/rules/rules.h`: the state of the game. `src/disk/disk.h`: SPO/OGE's interface.
- `gfx/README.md`: masks. `test/README.md`: the tests.
- The framework's `README.md`, `docs/tools.md`, `docs/getting-started.md`, and the doc of each library folder.

## The program

| Where | Files | What they do |
|---|---|---|
| main memory | `game/run.c`, `copy.c`, `text.c`, `rules/state.c`, `sound/` | the loop, the loads, the controls, text on the tilemap, the state, the sound |
| bank `rules` | `rules/rules.c` | the rules: one call a pass. They draw nothing |
| bank `view` | `view/view.c`, `sprites.c`, `hud.c` | the picture: Layer 2, sprites, the score |
| bank `setup` | `setup/setup.c`, `look.c`, `font.c` | what is made once, and the colours of a stage |
| bank `front` | `front/front.c`, `room.c` | title, scores, controls, the choice of a stage, name entry, the story |

`src/boot/`, `src/disk/`, `src/spooge.h`, `spooge.mk` and `tools/config.py`, `originals.py`, `pack.py`, `pictures.py`, `masks.py` are SPO/OGE's. Do not edit them.

### Time

The original makes a pass of its loop in 3 to 6 frames, 4.5 on average. Here a pass is always four and a half fiftieths of a second, also at 60 Hz. The rules run once a pass. Every picture is between the last two passes, at `view_part`, so things move on every frame.

### The rules

`rules.c` follows the original's order of work, because a collision uses the places that the pass before left. `test/reference/all.sh` runs it beside the original's own code with the same keys. Run it after every change there.

Two faults of the original are not kept: a shot that flies while a stage loads takes the sizes of the new stage, and between two stages the script makes no things. `docs/map.md` says why.

### The picture

- Layer 2 has two pictures, 256x192. The window is the left 192 columns. The panel at the right is drawn once.
- **Sky**: one palette entry, `INK_SKY`. The copper gives it a colour every 4 lines. The rows are filled only when the horizon moves.
- **Ground**: 64 rows of the original's stripes, one for each depth, are in RAM twice, the second time with the two colours in each other's place. A row of the picture is one DMA copy. At depth n the stripes repeat after n + 2 pixels, so a turn moves the row by a part of that.
- **Horizon**: 8 rows from the original's characters, made twice side by side at each new look.
- **What moves** is sprites of 4 bits. `setup.c` cuts every picture into tiles at the start, and makes two sizes between each two of the original's for things that keep their shape. The images of a stage at each depth are in PAGE_SLOTS.
- Pattern RAM is a cache of 128 tiles. The nearest thing has the lowest sprite number. A sprite that does not show keeps bit 6 of attribute 3.
- The sprites and the flip change while the beam is below the window.
- When a picture asks for more than 128 sprites, the tiles of the farthest things are left out.

### Colours

Layer 2 indexes 0 to 223 are those of the screens (`tools/art/screens.py`), 16 to 21 the horizon's, which each stage sets, and 240 on the program's. Sprites have group 0 for the player and one for each type of the stage. `looks[]` in `look.c` has the sky and the ground of each stage.

Stop the copper before a palette is written, and start it after. Its list selects palette entries.

### Sound

The frame interrupt calls `sound_frame`. It puts the original's driver data at 0xC000, runs `tune.c`, and puts the pages back. The tunes are on the first AY, the effects on the second. A voice stops the game, as in the original, and plays at 3.5 MHz with the original's timing. `sound_hold(1)` is the pause: the tune stops and the chip is silent. A read of the card has interrupts off.

## The pictures' tools

1. `tools/map/make.py` writes `map.json`, and `tools/map/check.py` checks it.
2. `tools/map/tables.py` writes `gfx/pictures.json` and `src/things/objects.h`.
3. `tools/art/paint.py` paints `art/` and writes `src/things/colours.h`. `colours.py` says what each thing is made of. `--sheet` makes `build/sheet.png`.
4. `tools/masks.py palette`, `make` and `check` make the palettes and the masks.

## Rules for a change

- State that more than one bank reads is in main memory: `rules/state.c` or `game/run.c`.
- An array of a bank goes behind `BANK_ARRAY` (`src/game/bank.h`), or z80asm warns. Use it outside functions: a static with a start value inside a function of a bank starts as 0.
- zsdcc makes wrong code for some right C. Two forms to keep away from: two arrays at the same index in one expression, and a field through a pointer in the condition of a loop. After a change to the rules, run `test/reference/all.sh` for the C, and a tour with `SH2_STATE=1` and `test/replay.py` for the code that the Next runs.
- A read of the card has interrupts off (`stage_load`).
- `orig_read` takes an offset inside the first page: below 8192.
- The game needs 2 MB, and the NEX header says so (`--nex-2mb` in the `Makefile`).

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/SpaceHarrierII.nex`. `make release` builds `build/release/SpaceHarrierII.nex`,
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

## The original files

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
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.
