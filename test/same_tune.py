"""Is the tune on the Next the original's? same_tune.py AY.TXT TUNE0.TXT. AY.TXT is from a run
that stays on the title, with SH2_AY=1. It is the player's memory, which has a new note one
frame before the chip, so a frame alone can differ. Two in a row must not."""
import sys

a, b = ([l for l in open(f) if l.startswith('ay')] for f in sys.argv[1:3])
start = max(range(len(a) - 200), key=lambda s: sum(x == y for x, y in zip(a[s:s + 200], b[3:203])))
same = [x == y for x, y in zip(a[start:], b[3:])]
rows = [i for i in range(len(same) - 1) if not same[i] and not same[i + 1]]
print(f'{sum(same)} of {len(same)} frames the same, {len(rows)} times two in a row differ')
sys.exit(bool(rows) or sum(same) < len(same) * .7)
