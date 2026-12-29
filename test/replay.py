"""The rules as the Next ran them against the same rules on the computer, which all.sh has
compared with the original: replay.py STATE.TXT STAGE. STATE.TXT is from a tour with
SH2_STATE=1. It needs build/reference/rules and SH2_ORIGINALS."""
import os, re, subprocess, sys

lines = [l.rstrip('\n') for l in open(sys.argv[1])]
at = {int(l.split()[0]): l for l in lines}
keys = {p: int(l.split()[2]) for p, l in at.items()}
names = {1: 'r', 2: 'l', 4: 'd', 8: 'u', 16: 'f'}
plan = sys.argv[1] + '.keys'
with open(plan, 'w') as f:
    for p in sorted(at):
        f.write(f"{p - 1} {''.join(n for b, n in names.items() if keys[p] & b) or '-'}\n")
o = os.environ['SH2_ORIGINALS']
run = subprocess.run(['build/reference/rules', f'{o}/Space Harrier 2 - Side A.dsk', f'{o}/Space Harrier 2 - Side B.dsk', plan,
                      str(max(at) + 1), sys.argv[2]], capture_output=True, text=True, env={**os.environ, 'LIVES': '1'})
ours = {int(l.split()[0]): l for l in run.stdout.splitlines()}


def plain(l):
    return re.sub(r' lives \d+', '', re.sub(r'^\d+ (keys \d+ )?', '', l))


same = 0
for p in sorted(at):
    if p not in ours or plain(at[p]) != plain(ours[p]):
        print(f'pass {p} differs, after {same} the same')
        for a, b in zip(plain(at[p]).split(' | '), plain(ours.get(p, '')).split(' | ')):
            if a != b:
                print('   Next    ', a, '\n   computer', b)
                break
        sys.exit(1)
    same += 1
print(f'{same} passes on the Next are the same')
