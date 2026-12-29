"""Compares two lists of states: same.py NAME ORIGINAL RULES."""
import sys

name, a, b = sys.argv[1], *(open(f).read().splitlines() for f in sys.argv[2:4])
for i, (p, q) in enumerate(zip(a, b)):
    if p != q:
        print(f'{name}: pass {i} of {len(a)} differs')
        for m, n in zip(p.split(' | '), q.split(' | ')):
            if m != n:
                print('   original', m, '\n   rules   ', n)
                break
        sys.exit(1)
n = min(len(a), len(b))
print(f'{name}: {n} passes the same, last {" ".join(a[n - 1].split()[1:6])}')
