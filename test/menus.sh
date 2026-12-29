#!/bin/bash
# The controls, pause and quit: test/menus.sh. The keys of the plan and what must follow.
cd "$(dirname "$0")/.." || exit 1
: "${SH2_RUNS:?set SH2_RUNS to a folder for the results}"
export SH2_WATCH="control_set control_turned sound_music front_choice world_state world_column world_row world_over world_lives"
export SH2_PLAN="1 c 1.4 - 2 n3 2.3 - 3 n5 3.3 - 4 n6 4.3 - 5 n6 5.3 - 6 n0 6.3 - 7 s 7.3 - 8.5 n7 8.7 - 9.5 n0 9.8 -
 14 n6 15 n7 16 n9 17 n8 18 - 18.5 p 18.8 - 21 r 21.3 - 23 q 23.4 -" SH2_SECONDS=60 SH2_LINES=2
export SH2_RUNS=$SH2_RUNS/menus PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES/menus
test/run.sh play > /dev/null 2>&1
python3 - "$SH2_RUNS/play/latest/watch.txt" <<'P'
import sys
seen = [(float(a), b, int(c)) for a, b, c in (l.split() for l in open(sys.argv[1]))]
def at(t, name):
    v = [c for a, b, c in seen if b == name and a <= t]
    return v[-1] if v else None
def moved(t0, t1, name):
    return [c for a, b, c in seen if b == name and t0 < a <= t1]
checks = {
    'Sinclair 1 is chosen': at(2.6, 'control_set') == 2,
    'up and down are turned': at(3.6, 'control_turned') == 1,
    'the tunes go off': at(4.6, 'sound_music') == 0,
    'and on': at(5.6, 'sound_music') == 1,
    'the next stage is chosen': at(9, 'front_choice') == 1,
    '6 goes left': (at(15, 'world_column') or 99) < (at(14, 'world_column') or 0),
    '7 goes right': (at(16, 'world_column') or 0) > (at(15, 'world_column') or 99),
    '9 goes down when turned': (at(17, 'world_row') or 0) >= (at(16, 'world_row') or 99),
    '8 goes up when turned': (at(18, 'world_row') or 99) < (at(17, 'world_row') or 0),
    'nothing moves in the pause': not moved(19, 21, 'world_column') + moved(19, 21, 'world_row') + moved(19, 21, 'world_lives'),
    'Q ends the game': 0 in moved(22.9, 23.6, 'world_lives')}
for k, v in checks.items():
    print('ok  ' if v else 'FAIL', k)
sys.exit(not all(checks.values()))
P
