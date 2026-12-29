#!/bin/bash
# Every stage with random keys: all.sh [SEED]. Six runs at a time.
cd "$(dirname "$0")/../.." || exit 1
seed=${1:-0}; export LIVES=1
mkdir -p build/reference
clang -O2 -Wall -o build/reference/original test/reference/original_z80.c || exit 1
clang -O2 -Wall -Wextra -Wno-sign-compare -fsanitize=address,undefined -Wl,-w -Isrc -o build/reference/rules test/reference/rules.c || exit 1
python3 - "$seed" <<'P'
import random, sys
for n in range(6):
    r, t, o = random.Random(int(sys.argv[1]) * 6 + n), 0, []
    while t < 20000:
        k = r.choice(['l', 'r', 'u', 'd', 'lu', 'ru', 'ld', 'rd', '-', '-'])
        if r.random() < .75:
            k = (k + 'f').replace('-', '')
        o.append(f'{t} {k}')
        t += r.randint(1, 14)
    open(f'build/reference/r{n}.txt', 'w').write('\n'.join(o))
P
{ for s in 0 1 2 3 4 5 6 7 8 9 10 11; do echo "$s build/reference/r$((s % 6)).txt 4000"; done
  for r in 4 9 14 15 16 17 18 19 20 21 22 23 24 25 26; do echo "0 build/reference/r$((r % 6)).txt 1500 $r"; done
} | xargs -P 6 -L 1 test/reference/compare.sh
