"""Paints the fonts, the horizons, the title room and the panel, in the 224 colours of `screen`."""
import os

CLEAR = 227
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# index: colour. 0 to 15 are the text's
COLOURS = {0: '000', 1: '000', 2: '002', 4: '777', 5: '776', 6: '774', 7: '762', 8: '750', 9: '640', 10: '530', 11: '420', 14: '777', 15: '111'}
RAMPS = {
    'far':   (16, '011 122 233 344 455 566'),           # horizons, given their colours by the stage
    'hair':  (32, '100 210 320 430 541 652 763 775'), 'skin': (40, '210 310 420 531 642 653 764 775'),
    'scarf': (48, '001 012 023 034 145 256 367 577'), 'cloak': (56, '100 200 300 400 510 620 731 742'),
    'gold':  (64, '110 210 320 430 540 650 760 774'), 'star': (72, '100 200 300 500 610 720 750 773'),
    'floor': (80, '101 202 303 404 515 626 737 757'), 'night': (88, '000 001 002 112 113 224 335 446'),
    'steel': (96, '011 112 223 334 445 556 667 777'), 'glow': (104, '010 020 031 042 153 264 475 677'),
    'dusk':  (112, '101 102 203 304 415 526 637 757'),
}
for start, text in RAMPS.values():
    for i, c in enumerate(text.split()):
        COLOURS[start + i] = c


def paint(shape, tone, save, pictures, bytes_of, code):
    palette = [(0, 0, 0)] * 256
    for i, c in COLOURS.items():
        palette[i] = tuple(int(v) * 255 // 7 for v in c)
    palette[CLEAR] = (255, 0, 255)

    def ramp(name, t):
        start, text = RAMPS[name]
        n = len(text.split())
        return start + max(0, min(n - 1, int(t * n)))

    def plain(id_):
        p = pictures[id_]
        w, d = p['width_bytes'], bytes_of(p)
        return [[d[y * w + (x >> 3)] >> (7 - x % 8) & 1 for x in range(8 * w)] for y in range(len(d) // w)]

    # letters: light at the top, gold at the foot, with a dark edge at the right and below
    s = plain('front/font')
    out = []
    for y, row in enumerate(s):
        r = y & 7
        line = []
        for x in range(8):
            if row[x]:
                line.append((4, 4, 5, 6, 7, 8, 9, 10)[r])
            elif r and x and s[y - 1][x - 1] or x and row[x - 1] or r and s[y - 1][x]:
                line.append(1)
            else:
                line.append(CLEAR)
        out.append(line)
    save('front/font', out, palette)

    s = plain('front/horizon')
    out = []
    for c in range(len(s) // 8):
        cell = s[8 * c:8 * c + 8]
        for y in range(8):
            out.append([CLEAR if not cell[y][x] and not any(cell[k][x] for k in range(y)) else
                        ramp('far', max(0, min(.99, tone(cell, x, y) * .7 + .3 - y * .05))) for x in range(8)])
    save('front/horizon', out, palette)

    s = plain('front/room')
    out = []
    for c in range(len(s) // 8):
        cell = s[8 * c:8 * c + 8]
        for y in range(8):
            out.append([ramp('steel', tone(cell, x, y) * .85 + .1 * cell[y][x]) for x in range(8)])
    save('front/room', out, palette)

    whole = plain('front/panel0') + plain('front/panel1')
    out = []
    for y, row in enumerate(whole):
        line = []
        for x, v in enumerate(row):
            t = tone(whole, x, y)
            t = t * .85 + .12 * v
            if y < 42:
                n = 'gold' if y > 9 else 'star'
            elif y < 70:
                n = 'star' if x < 14 or x > 50 or y < 42 else 'gold'
            elif y < 124:
                face = ((x - 32) / 13) ** 2 + ((y - 101) / 25) ** 2 < 1
                n = 'skin' if face else 'hair'
            elif y < 176:
                n = 'scarf' if abs(x - 34) < 12 + (y - 124) * .04 else 'cloak'
            else:
                n = 'floor'
            line.append(ramp(n, t) if v or t > .3 else 88)
        out.append(line)
    save('front/panel0', out[:96], palette)
    save('front/panel1', out[96:], palette)


# the loading screen has a palette of its own: a ramp of 12 for each colour of the original's
LOADING = {
    1: '001 002 003 013 014 125 136 246 257 367 477 577',      # the floor
    2: '100 200 300 400 500 510 620 630 740 750 762 773',      # planets and mountains
    4: '010 020 021 031 132 142 243 254 365 465 576 677',      # the giants
    5: '011 012 122 023 134 145 256 267 367 377 577 677',      # the head
    6: '110 210 320 420 430 540 650 750 760 762 774 776',      # the numeral and the small print
    7: '112 223 334 445 456 556 667 667 677 777 777 777',      # the name
    0: '000 001 001 002 002 003 012 013 103 113 123 224',      # what is behind
}


def loading(tone, save, screen):
    """Paints the original's loading screen, `screen` its 6912 bytes."""
    palette = [(0, 0, 0)] * 256
    for k, text in LOADING.items():
        for i, c in enumerate(text.split()):
            palette[16 * k + i] = tuple(int(v) * 255 // 7 for v in c)
    palette[CLEAR] = (255, 0, 255)
    bits = [[screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - x % 8) & 1 for x in range(256)] for y in range(192)]
    # what is outside every shape: dark pixels that the edge of the picture reaches
    outside, todo = set(), [(x, y) for x in range(256) for y in (0, 100, 191)] + [(x, y) for x in (0, 255) for y in range(192)]
    while todo:
        x, y = todo.pop()
        if 0 <= x < 256 and 0 <= y < 192 and not bits[y][x] and (x, y) not in outside:
            outside.add((x, y))
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]

    def edge(x, y):
        """Is it the dark line round a shape? Stars have none."""
        near = [(x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1)
                if 0 <= x + dx < 256 and 0 <= y + dy < 192 and bits[y + dy][x + dx]]
        return any(sum(bits[yy][xx] for yy in range(max(0, b - 2), min(192, b + 3)) for xx in range(max(0, a - 2), min(256, a + 3))) > 4
                   for a, b in near)

    out = []
    for y in range(192):
        row = []
        for x in range(256):
            a = screen[6144 + (y >> 3) * 32 + (x >> 3)]
            ink, paper = a & 7, a >> 3 & 7
            v = bits[y][x]
            if ink == 0 and paper:                  # drawn the other way round
                ink, paper, v = paper, ink, 1 - v
            t = tone(bits, x, y)
            if a & 7 == 0 and a >> 3 & 7:
                t = 1 - t
            if v:
                if ink == 1:                        # far away the floor is pale
                    shade = max(2, 11 - (y - 80) // 9) if y > 80 else 5
                elif ink == 7:                      # letters like metal
                    shade = 11 - abs((y % 46) - 14) // 4
                    shade = max(4, min(11, shade))
                else:
                    shade = int(2 + t * 8.5 - (y % 60) / 40)
                row.append(16 * ink + max(1, min(11, shade)))
            elif y > 82 and ink == 1:
                row.append(max(0, 5 - (y - 82) // 16))
            elif (x, y) in outside and not edge(x, y):
                row.append(max(1, min(7, 1 + y // 14)) if y <= 82 else max(1, 5 - (y - 82) // 16))
            else:
                row.append(0)
        out.append(row)
    save('loading/screen', out, palette)
