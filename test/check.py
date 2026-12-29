"""Judges the files of a run: check.py NAME FOLDER."""
import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def boot(folder):
    """Layer 2 has the painted loading screen: every index, and every colour in use."""
    from PIL import Image
    im = Image.open(os.path.join(ROOT, 'art', 'loading', 'screen.png'))
    want, ram = im.tobytes(), open(f'{folder}/dump-boot-ram.bin', 'rb').read()[:49152]
    colours = open(os.path.join(ROOT, 'gfx', 'palettes', 'loading.nxp'), 'rb').read()
    shown = open(f'{folder}/dump-boot-pal.bin', 'rb').read()
    bad = sum(x != y for x, y in zip(want, ram))
    wrong = [i for i in set(want) if colours[2 * i:2 * i + 2] != shown[2 * i:2 * i + 2]]
    print(f'boot: {bad} wrong pixels, {len(wrong)} wrong colours')
    return not bad and not wrong and len(ram) == 49152


def play(folder):
    lines = open(f'{folder}/play.txt').read().splitlines()
    step = max(1, len(lines) // int(os.environ.get('SH2_LINES', '12')))
    print('\n'.join(lines[::step] + lines[-1:]))
    if os.path.exists(f'{folder}/tour.txt'):
        print(open(f'{folder}/tour.txt').read())
    return bool(lines)



pause = play


def first(folder):
    last = open(f'{folder}/play.txt').read().splitlines()[-1].split()
    print('first:', ' '.join(last[:14]))
    return int(last[last.index('pictures') + 1]) > 20 and last[last.index('error') + 1] == '0'


sys.exit(0 if globals()[sys.argv[1]](sys.argv[2]) else 1)
