"""Paints every picture: art/*.png from the original's shapes, then palettes and masks.

    python3 tools/art/paint.py [--sheet]

Each thing has 15 colours and the clear one. Index 0 is the dark line, 1 and 2 are dark
and middle shades of it, 4 to 9 the ramp of its first material from dark to light, 10 to 13
that of the second, 14 the light and 15 one more colour. The shade of a pixel comes from how
many bits are set near it, so the original's dot patterns become even tones."""
import json, math, os, sys
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(ROOT, 'tools', 'map'), os.path.dirname(os.path.abspath(__file__))]
import disk
from colours import THINGS, PLAYER, POSES, BOARD, SCREEN, palette16

CLEAR = 227
TABLE = json.load(open(os.path.join(ROOT, 'gfx', 'pictures.json')))
REGION = {}
for r in TABLE['regions']:
    data = b''.join(disk.image(p['file'])[p['offset']:p['offset'] + p['length']] for p in r['pieces'])
    REGION[r['name']] = (int(r['first'], 16), data)
PICTURES = {p['id']: p for p in TABLE['pictures']}
CODE = REGION['code'][1]
OUTLINE = CODE[0xFC00 - 0x6A00:0xFD00 - 0x6A00]


def bytes_of(p):
    first, data = REGION[p['region']]
    at = int(p['address'], 16) - first
    return data[at:at + p['width_bytes'] * p['height'] * p.get('count', 1)]


def shape(p, mask=None):
    """Rows of 0 dark, 1 light, None clear."""
    w, d = p['width_bytes'], bytes_of(p)
    out = []
    for y in range(len(d) // w):
        row = []
        for x in range(w):
            v = d[y * w + x]
            m = mask[y * w + x] if mask else OUTLINE[v]
            row += [1 if v >> b & 1 else None if m >> b & 1 else 0 for b in range(7, -1, -1)]
        out.append(row)
    return out


def tone(s, x, y):
    """How light it is around a pixel, 0 to 1: the dot patterns have a period of 2 and 4."""
    n = t = 0
    for dy, dx, k in ((0, 0, 2), (0, 1, 2), (1, 0, 2), (1, 1, 2), (0, -1, 2), (-1, 0, 2), (-1, -1, 1), (1, -1, 1), (-1, 1, 1),
                      (0, 2, 1), (2, 0, 1), (0, -2, 1), (-2, 0, 1)):
        yy, xx = y + dy, x + dx
        if 0 <= yy < len(s) and 0 <= xx < len(s[0]) and s[yy][xx] is not None:
            n += k
            t += k * s[yy][xx]
    return t / n if n else 0


def lines(s, x, y):
    """Is a dark pixel part of a line, and not of a dot pattern?"""
    def dark(dx, dy):
        yy, xx = y + dy, x + dx
        return not (0 <= yy < len(s) and 0 <= xx < len(s[0])) or not s[yy][xx]
    return dark(1, 0) and dark(-1, 0) or dark(0, 1) and dark(0, -1) or \
        dark(1, 1) and dark(-1, -1) and not (dark(1, -1) and dark(-1, 1)) or \
        dark(1, -1) and dark(-1, 1) and not (dark(1, 1) and dark(-1, -1))


def colour(s, look):
    h, w = len(s), len(s[0])
    cols = [x for x in range(w) for y in range(h) if s[y][x] is not None] or [0]
    x0, x1 = min(cols), max(cols)
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            v = s[y][x]
            if v is None:
                row.append(CLEAR)
                continue
            t = tone(s, x, y)
            u = (x - x0 + .5) / (x1 - x0 + 1) * 2 - 1       # -1 left, 1 right
            r = (y + .5) / h                                  # 0 top, 1 foot
            which = look(u, r, t) if look else 'a'
            if not v and lines(s, x, y):
                row.append(0 if t < .45 else 1)
                continue
            t += .12 * (-u * .5 + .5 - r)                     # the light is up and to the left
            if which == 'a':
                row.append(4 + max(0, min(5, int(t * 6.4))))
            elif which == 'b':
                row.append(10 + max(0, min(3, int(t * 4.3))))
            else:
                row.append(which)
            if v and t > 1.02 and which in ('a', 'b'):
                row[-1] = 14
        out.append(row)
    return out


def save(id_, rows, palette):
    path = os.path.join(ROOT, 'art', id_ + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([c for rgb in palette for c in rgb])
    im.putdata([v for r in rows for v in r])
    im.save(path)


def up(v):
    return v * 255 // 7


def full(pal16):
    p = [(0, 0, 0)] * 256
    p[:16] = [tuple(up(c) for c in rgb) for rgb in pal16]
    p[CLEAR] = (255, 0, 255)
    return p


NEUTRAL = full([(i // 2,) * 3 for i in range(16)])


def main():
    objects = json.load(open(os.path.join(ROOT, 'tools', 'map', 'objects.json')))['objects']
    done, drawn, sheets = {}, {}, []
    for n, sizes in enumerate(objects):
        name, main_, second, extra, look = THINGS[n]
        row = []
        for id_ in sizes:
            if id_ not in done:
                done[id_] = n
                drawn[id_] = colour(shape(PICTURES[id_]), look)
                save(id_, drawn[id_], NEUTRAL)
            row.append(drawn[id_])
        sheets.append((n, name, row, palette16(main_, second, extra)))
    row = []
    for n in range(21):
        mask = CODE[(CODE[0xCF1D - 0x6A00 + 4 * n] | CODE[0xCF1E - 0x6A00 + 4 * n] << 8) - 0x6A00:][:120]
        rows = colour(shape(PICTURES[f'player/pose{n}'], mask), POSES[n])
        save(f'player/pose{n}', rows, NEUTRAL)
        row.append(rows)
    for n in range(3):
        rows = colour(shape(PICTURES[f'player/board{n}']), BOARD)
        save(f'player/board{n}', rows, NEUTRAL)
        row.append(rows)
    sheets.append((99, 'player', row, PLAYER['palette']))
    import screens
    screens.paint(shape, tone, save, PICTURES, bytes_of, CODE)
    parts = disk.cut(disk.file_parts('PICTURE'), 128, 6912)
    screens.loading(tone, save, disk.get(1, parts))
    colours_h(objects)
    os.makedirs(os.path.join(ROOT, 'gfx', 'palettes'), exist_ok=True)
    if '--sheet' in sys.argv:
        sheet(sheets)


def word(rgb):
    r, g, b = rgb
    return r << 5 | g << 2 | b >> 1, b & 1


def colours_h(objects):
    def line(p):
        return '    { ' + ', '.join('0x%02X, %d' % word(c) for c in p) + ' },'
    text = ['/* Written by tools/art/paint.py: 16 colours of 2 bytes, RRRGGGBB and the last bit of blue. */',
            'const uint8_t thing_colours[][32] = {']
    text += [line(palette16(*THINGS[n][1:4])) for n in range(len(objects))]
    text += ['};', 'const uint8_t player_colours[1][32] = {', line(PLAYER['palette']), '};', '']
    open(os.path.join(ROOT, 'src', 'things', 'colours.h'), 'w').write('\n'.join(text))


def sheet(sheets):
    z, wide = 3, 1500
    im = Image.new('RGB', (wide, 6000), (72, 100, 160))
    from PIL import ImageDraw
    d, x, y, tall = ImageDraw.Draw(im), 0, 0, 0
    for n, name, pictures, pal in sheets:
        rgb = [tuple(up(c) for c in p) for p in pal]
        need = sum(len(p[0]) * z + 6 for p in pictures) + 6 if n != 99 else wide
        if x + need > wide:
            x, y, tall = 0, y + tall + 16, 0
        d.text((x, y), f'{n} {name}')
        for p in reversed(pictures) if n != 99 else pictures:
            if x + len(p[0]) * z > wide:
                x, y, tall = 0, y + tall + 4, 0
            for r, line in enumerate(p):
                for c, v in enumerate(line):
                    if v != CLEAR:
                        im.paste(rgb[v], (x + c * z, y + 12 + r * z, x + c * z + z, y + 12 + r * z + z))
            x, tall = x + len(p[0]) * z + 6, max(tall, len(p) * z + 12)
        x += 10
    im = im.crop((0, 0, wide, y + tall))
    im.save(os.path.join(ROOT, 'build', 'sheet.png'))
    print(im.size)


if __name__ == '__main__':
    main()
