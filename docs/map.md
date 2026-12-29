# The original: Space Harrier II, Grandslam, +3 disk

This is the map of the two disk sides and the rules of the game, in our own words. `tools/map/map.json` has the place of every item, `tools/map/make.py` writes it, and `tools/map/check.py` checks it against the disks. Addresses are those of the running original. A word is low byte first.

## The disks

Both sides have 40 tracks of 9 sectors, 512 bytes each. `tools/map/disk.py` finds a sector by its track and number.

| Side | Tracks | What is there |
|---|---|---|
| A | 1 to 11 | a +3DOS disk with one reserved track: `DISK` (the BASIC loader), `PICTURE` (the loading screen), `CODE` (37824 bytes at 0x6A00). Each file starts with a header of 128 bytes |
| A | 37 to 39 | the sound driver with its tunes and effects, 24 sectors, at 0xC000 in bank 6 |
| B | 1 to 24 | the stages with a tune and scenery, 13 sectors each: a whole track and 4 sectors of the next |
| B | 25, 26 | the two bonus stages. They have the same data |
| B | 27 to 39 | the bosses of the last round, a track each |

Side B has no files. Nothing is packed or scrambled on either side.

The loader clears memory above 27000, pokes three bytes of BASIC's variables, loads the picture to the screen and the code to 0x6A00, and calls 0x9E98.

The start-up moves the panel from 0xE600 to the right of the screen, sets interrupt mode 2, makes its tables, loads the sound driver, and asks for side B.

Bytes that no item has:

- Side A, 0x8565 to 0x9E95 of `CODE`: what was in the stage area when the disk was made. The first stage load writes over it.
- Side A, the parts of `CODE` that are buffers, and the ends of the last sectors of files.
- Side B, after the end of each stage (`size` in the stage table): leftovers of longer stages.
- A few bytes inside stages that no pointer reaches: the end of a path after a jump, and copies of pictures and steps that nothing uses.

## The screen

The play window is 192x192 at the left. The panel at the right is 64x192 and does not change, except for the score, the best score and the lives in it. The original draws the window in a buffer of 24 bytes a row at 0xDD00.

| Place | What |
|---|---|
| window, rows 0 to horizon | the sky, one attribute for the stage |
| window, 8 rows on the horizon | the horizon: 24 characters of 8x8, one line. It turns with the player, one pixel a pass |
| window, below | the ground: stripes that run to the middle of the horizon, and bands that come nearer |
| panel | score, best score, lives |

The horizon row is 0xCC1C, 120 to 152. The colours are two attributes for each stage: sky, and ground.

### The ground

The original has 64 patterns of 32 bytes at 0xF400, one for each depth. A pattern is stripes in two colours. At depth n, 0 the farthest, two stripes together are n + 2 pixels wide. Eight phase tables at 0xF200 say how far each row moves to the side, for the 8 steps of the turn (0xCBDA). Bit p of the byte at 0xFD80 + n says if the n-th row of the picture has its colours in each other's place, with p the phase 0xCC13. It goes back by 2 a pass, or by 3 while the player climbs.

With `eye` = 0xCC12, from 0x40 at the top to 0x20 at the ground, the original steps through the 64 rows by `eye` / 64: a low eye shows fewer rows.

## Objects

One pool for each class. Each pool has a fixed size, and a new object is lost when the pool is full.

| Class | Size | State byte |
|---|---|---|
| scenery | 10 | 1. It comes nearer by 4 in z each pass |
| enemies and bosses | 11 | 0x80. They follow a path |
| own shots | 5 | 0x81. z goes up by 8 each pass |
| enemy shots | 6 | they fly to where the player was |

An object has a place: `x` from 0 to 0x7FF with 0x400 in the middle, `y` from 0 (the ground) up, and `z` from 0 (at the player) to 0x7F. Farther objects are drawn first. Objects with the same z are drawn in the order of their pools.

### The place on the screen

`P[z]` is the table at 0xEF00, 0 to 57, near to far. All products are 8 bits by 8 bits.

- foot of the ground at z: `191 - P[z] + (P[z] * (horizon - 120)) / 64`, in rows from the top.
- `scale(z)` = `(62 - P[z']) / 64`, with `z'` = z for scenery and z / 4 for enemies and shots.
- bottom row = foot - `y` * scale
- middle column = 128 + (`x` - 0x400) * (248 - 4 * `P[z'']`) / 256, with 32 as the left edge of the window. The place that the rules keep is the left edge of the picture, 4 pixels to the left for each byte of its width. `z''` is z for scenery, z / 4 for enemies and shots, and z / 8 when bit 0 of the flags is set.

An object is not drawn when its middle is more than 128 from the centre or when it is above the window.

While the player is in columns 1 to 6, scenery moves by +8 in x each pass. In columns 15 to 20 it moves by -8. Enemies and shots do not move with the turn.

### Types

A type has a list of sizes, flags, and a byte that is not used. A list entry is 5 bytes: the least z, a width code, the height, and the picture. The first entry with z at or above its limit is the size. The list of stage 21's boss ends at z 55, because it never comes nearer.

Width codes 0 to 7 are 1, 2, 3, 4, 5, 6, 6 and 8 bytes. Pictures are plain bitmaps, top row first, with no mask. The mask of each byte comes from the table 0xFC00: what is around the set bits is black.

| Flag | What it says |
|---|---|
| 0x80 | a shot stops at it, and it can be destroyed. Without it, a shot bounces off |
| 0x40 | a destroyed enemy falls: y -8 and z -4 each pass while it explodes |
| 0x20 | the player falls over it when he runs into it on the ground |
| 0x10 | it flashes |
| 0x08 | it stands still |
| 0x04 | the player can go through it |
| 0x01 | the other scale for x |

Types that every stage has: 0 the player's shot, 1 and 2 the two pictures of the explosion, 3 and 4 the enemy shot. The stage's own start at 5.

## The stage table

27 records of 12 bytes at 0xAEDD.

| Offset | What |
|---|---|
| 0 | the number of the stage, 1 to 12. 0 is a bonus stage, 13 the last round |
| 1 | the routine of the boss, 1 to 13. 0: no boss |
| 2, 3 | attributes of the ground and of the sky |
| 4 | the horizon map |
| 6 | the name: screen place, height, characters, 0 |
| 8 | the size of the data |
| 10, 11 | the first track, and how many whole tracks before the last 9 sectors |

The order of play: stages 0 to 3, a bonus, 5 to 8, a bonus, 10 to 13, then the bosses 14 to 26 one after the other. The player chooses the first stage of 12 on the title. From the first stage, play goes through the table in its order. From another one, it goes through the rest of the 12 with no bonus stage, then on from record 1 of the table to the end.

## The data of a stage

At 0x8565: the script, the table of spawns, the table of steps, the size (all words), then the types, 4 bytes each.

### The script

Read when the wait is over. A byte below 0x80 is a wait in passes.

| Bytes | What |
|---|---|
| 0x80 + type, n | scenery of that type at x = 0x200 + 4 * n, y 0, z 0x7F |
| 0xC0 + type, n | an enemy of that type, from spawn n |
| 0xE3 | a chain starts: the first enemy that is destroyed takes all the others with it |
| 0xFE | in a bonus stage: the end |
| another from 0xE0, word | the boss. The word is its list for the bosses that have one |

A spawn is 8 bytes: x (word), y, z, the path (word), the number of hits, and one that is not used.

### A path

| Byte | What |
|---|---|
| below 0xF3, n | the step with this number, n + 1 passes long |
| 0xF3, 0xF4 | the player can be hit by it, or not |
| 0xF5, word | go on there |
| 0xF6 | it now takes 3 hits |
| 0xF7, 0xF8 | shots bounce off, or not |
| 0xF9, word | go on there, unless a thing was hit and not destroyed since the last time |
| 0xFA, 0xFB | it flashes for 15 or 31 passes |
| 0xFD, 0xFE | it fires: from the ground, or from its own height |
| 0xFF | it goes away |

A step is 4 bytes: x (word), y, z, added each pass.

## The bosses

Every boss is made of enemies of the pool. The boss routine watches them:

| Boss | It is destroyed when |
|---|---|
| 1 | the three parts after the first enemy are shot. The first one then explodes by itself |
| 2 | its eight parts are shot. The body stands still, comes 4 nearer each pass from then to z 7, and starts again with 20 hits, or 9 in the last round |
| 3, 7, 12 | the head is shot. The tail goes with it, part after part. The list makes it again when it left without being shot |
| 4, 8 | all five parts are gone |
| 5, 9, 13 | the first enemy is gone |
| 6 | the first enemy is gone, or it was hit in three turns of its path |
| 10 | one hit counts, and it is gone |
| 11 | the second face is shot. The other three explode with it |

Then there is a pause of 16 passes, the next stage gets its sky and its ground, and the horizon grows out of the ground.

## The player

He stands in column 1 to 20 (0xCC18, start 11) and row 3 to 19 (0xCC1A). Row 19 is on the ground. One column or row a pass. Each row down moves the horizon 2 rows down and takes 2 from the eye.

| Column | x of a shot | |
|---|---|---|
| 1 to 20 | the table at 0xB214, 944 to 1112 | about 8 a column |

A shot starts at the player's x and at the height in 0xB240, z 0. There is a wait of 3 passes between two shots.

Pictures: 21 poses of 24x40 with a mask. Poses 0 to 4 fly, by the row. 5 to 8 run, one each pass. 9 to 13 fall, 14 to 16 stand on the board at the end of a stage, by the row, 17 to 20 trip and stand.

States (0xCBFC), each with phases (0xCBFE):

| State | What happens |
|---|---|
| 0 | flying or running |
| 1 | a bonus stage: he gets on the board, rises, comes down to row 15 and rides |
| 2 | hit: he cries, falls to the ground, and lies there for 6 passes twice |
| 3 | he trips over something: 5, 4 and 4 passes, and loses no life |
| 4 | he blinks for 48 passes, and nothing hits him |
| 5 | the start of a game: he runs up to row 15 |

After state 2 a life is gone. There are 5 lives at the start and 99 at most.

### What hits him

An object with z below 8 hits when its middle is within half its width of the player's, and its rows meet his 40. Scenery with flag 0x20 makes him trip when he is on the ground. All else costs a life. State 0 only.

### What a shot hits

z within 4, the middle within half of both widths, and rows that meet. A thing without flag 0x80 sends the shot down and away for 15 passes. A thing with it loses one hit.

An enemy shot flies in a straight line from the enemy to where the player was when it was fired, z -4 each pass.

## Score

Digits, 8 of them, the last always 0.

| For | Points |
|---|---|
| each pass | 300 |
| each enemy or part that a shot destroys or wears down | 1500 |
| each enemy counted in a bonus stage | 50000 |

A life each time the digit of the millions changes. The points run in state 0 only.

In a bonus stage the panel counts what was shot. At its end the count goes down to 0, one a pass, with points for each.

The table has 7 best scores, from 1000000 down to 400000 in the program's own list, with 3 letters each.

## Sound

The driver of side A runs once each interrupt. It has three channels of the AY. A tune is three lists of patterns, one for each channel. A pattern has notes with lengths, rests, instruments and arpeggios. The tables are at 0xC9EF (tunes), 0xC9A9 and 0xC9CC (patterns), 0xC5C1 (arpeggios), 0xCC65 (instruments), 0xCD3D (notes) and 0xCD09 (effects). An instrument has an attack, a decay, a level, a release, a slide of the pitch and a vibrato, and says whether it has tone, noise or the envelope of the chip.

| Tune | When |
|---|---|
| 0 | the title and the play |
| 1 | no code starts it |
| 2 | the best scores, after a game |
| 3 | the end of the last round |
| 4 | a boss comes |

A tune starts again when one of its three lists ends.

The driver's data also has two voices, at 0xCE60 and 0xDF17: a length, a delay, and a level of the AY for each value, 386 T and 1010 T apart. The second one plays when the player is hit, the first when he comes back. The program stops for them. A third one, for the load of a stage, is three silent bytes.

The beeper makes the shot, the hit, and the shot that bounces: one bit from a byte of the ROM each 80 T-states or so, 400, 1000 or 30 times. The pitch comes from the wait in the loop. The program stops for them.

## Screens

1. Side B is asked for once, after the start.
2. The best scores and the credits change every 250 passes. Keys: start, controls.
3. The controls: four sets of keys or joystick, the direction of up and down, and the sound: tunes or effects.
4. The choice of a stage: a room with a window. Left and right turn through 12 stages, and the horizon, the sky and the name change.
5. Play. A pass of the main loop takes 3 to 6 frames of a fiftieth, 4 or 5 nearly always, by how much there is to draw. Pause on one key, go on with another, and one goes back to the menu.
6. The end of a game: the words for 5 seconds, then three letters when the score is one of the seven best.
7. The end of the last round: the player rides away, then three pages of text.

| Control | Keys |
|---|---|
| keyboard | Z left, X right, O and K for the two directions, Space fires |
| joystick | Kempston, or either joystick of the +3 (6 to 0, and 1 to 5) |
| up and down | a switch in the controls: as an aeroplane, or as they look |
| menus | S starts, C is for the controls, 1 to 6 and 0 in them |
| in play | P pauses, R goes on, Q goes back to the menu |

## Between two stages

When a boss is gone, 16 passes go by. At the 8th the colours and the horizon change, and at the 7th the next stage loads. Until then the original goes on reading its script after its end, in other data. The waits that it finds there are the pause before the next stage, often 100 passes. The things that it finds have no type.

A shot that flies while a stage loads keeps the address of its sizes in the old stage. The original then reads it from the new data, and can stop.

The new game keeps the waits, leaves out the things with no type, and gives the shots the sizes of the new stage.

## Faults to keep

- A pool that is full loses the new object, so a busy wave can miss an enemy.
- What an enemy fires keeps its place in the count when a stage ends, so later stages can have fewer enemy shots.
- Things at the same z are drawn by their pool, so a shot can be drawn over what it passes.
