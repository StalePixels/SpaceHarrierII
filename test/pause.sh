#!/bin/bash
# The pause is silent, and R, P and fire each end it: test/pause.sh. MAME records the sound to
# a file, with no sound card.
cd "$(dirname "$0")/.." || exit 1
: "${SH2_RUNS:?set SH2_RUNS to a folder for the results}"
export SH2_RUNS=$SH2_RUNS/pause PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES/pause
mkdir -p "$SH2_RUNS"
WAV=$(cd "$SH2_RUNS" && pwd)/pause.wav
sed "s#^mame .*#mame -nothrottle -wavwrite $WAV#" test/scenarios/play.scn > test/scenarios/pause.scn
export SH2_WATCH="passes_done" SH2_SECONDS=62 SH2_SNAPS="${SH2_SNAPS:-}"
export SH2_PLAN="1 s 1.4 - 3 fire 3.3 - 10 p 10.3 - 14 r 14.3 - 17 p 17.3 - 21 p 21.3 - 24 p 24.3 - 28 fire 28.3 -"
test/run.sh pause > "$SH2_RUNS/out.txt" 2>&1
rm test/scenarios/pause.scn
python3 - "$SH2_RUNS/pause/latest" "$WAV" <<'P'
import array, sys, wave
folder, path = sys.argv[1:]
seen = [(float(l.split()[0]), int(l.split()[2])) for l in open(f'{folder}/watch.txt')]
zero = float(open(f'{folder}/title.txt').read())
w = wave.open(path)
rate, channels = w.getframerate(), w.getnchannels()
def loud(t0, t1):
    """How far the sound goes from its middle, from t0 to t1 after the title."""
    w.setpos(int((zero + t0) * rate))
    a = array.array('h', w.readframes(int((t1 - t0) * rate)))
    return max(max(a[c::channels]) - min(a[c::channels]) for c in range(channels))
def passes(t0, t1):
    return sum(t0 < t <= t1 for t, _ in seen)
bad = 0
play = loud(7, 9.5)
for name, a, b in (('R', 10.6, 13.9), ('P', 17.6, 20.9), ('fire', 24.6, 27.9)):
    still, quiet, on, sound = passes(a, b), loud(a, b), passes(b + .6, b + 2.5), loud(b + .6, b + 2.5)
    # a voice stops the play for a second, so few passes can follow
    ok = not still and quiet < play / 50 and on > 5 and sound > play / 5
    bad |= not ok
    print('ok  ' if ok else 'FAIL', f'{name}: passes in the pause {still}, after it {on}; sound in play {play}, in the pause {quiet}, after it {sound}')
sys.exit(bad)
P
