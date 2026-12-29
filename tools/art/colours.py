"""The materials, and what each thing is made of. A colour is three digits, red, green and
blue, each 0 to 7. A look says for a place (u -1 left to 1 right, r 0 top to 1 foot, t the
tone) which material is there: 'a', 'b', or an index."""

RAMPS = {name: [tuple(map(int, c)) for c in text.split()] for name, text in {
    'stone':  '111 222 333 444 555 666', 'steel':  '112 223 334 446 557 667', 'sand':   '210 321 432 543 654 765',
    'wood':   '100 210 310 421 532 643', 'leaf':   '010 020 130 241 352 463', 'moss':   '010 120 230 341 452 563',
    'red':    '100 200 400 510 631 742', 'rose':   '101 202 413 524 635 746', 'gold':   '210 320 430 541 651 762',
    'blue':   '001 002 013 125 236 447', 'violet': '102 203 314 425 536 647', 'teal':   '011 022 133 244 355 466',
    'orange': '200 310 420 530 641 752', 'skin':   '210 310 421 532 643 754', 'ice':    '012 123 234 356 467 577',
    'bone':   '221 332 443 554 665 776', 'fire':   '300 510 620 730 751 773', 'green':  '010 030 040 151 262 473',
    'pink':   '201 302 413 525 636 747', 'dark':   '000 111 112 223 334 445',
}.items()}


def palette16(main, second, extra):
    a, b = RAMPS[main], RAMPS[second]
    black, dim = (0, 0, 0), tuple(max(0, c // 2) for c in a[1])
    return [black, dim, tuple((x + y) // 2 for x, y in zip(a[0], a[1])), (7, 0, 7), *a,
            b[0], b[2], b[3], b[5], (7, 7, 7), tuple(map(int, extra))]


def eyes(rows, inner=.15, outer=.55, then='a'):
    """The second material in a band of rows, on both sides of the middle."""
    return lambda u, r, t: 'b' if rows[0] < r < rows[1] and inner < abs(u) < outer else then


def below(line, a='a', b='b'):
    return lambda u, r, t: b if r > line else a


def middle(half, a='a', b='b'):
    return lambda u, r, t: b if abs(u) < half else a


def ring(size, a='a', b='b'):
    return lambda u, r, t: b if u * u + (2 * r - 1) ** 2 < size * size else a


def bands(n, a='a', b='b'):
    return lambda u, r, t: b if int(r * n) & 1 else a


BIRD = middle(.3)
THINGS = {
    0: ('shot', 'ice', 'blue', '077', ring(.5, 'b', 'a')),
    1: ('burst', 'fire', 'red', '770', ring(.55, 'b', 'a')),
    2: ('burst', 'fire', 'red', '770', ring(.55, 'b', 'a')),
    3: ('bullet', 'orange', 'fire', '770', ring(.6)),
    4: ('fern', 'leaf', 'rose', '700', below(.55, 'a', 'a')),
    5: ('glider', 'steel', 'red', '700', BIRD),
    6: ('glider', 'steel', 'red', '700', BIRD),
    7: ('glider', 'steel', 'red', '700', BIRD),
    8: ('fir', 'leaf', 'wood', '460', lambda u, r, t: 'b' if r > .8 and abs(u) < .35 else 'a'),
    9: ('head', 'moss', 'gold', '700', eyes((.3, .5))),
    10: ('turtle', 'moss', 'sand', '700', below(.6)),
    11: ('shell', 'moss', 'sand', '700', below(.8)),
    12: ('shell', 'moss', 'gold', '700', below(.72)),
    13: ('shell', 'moss', 'sand', '700', below(.8)),
    14: ('puff', 'rose', 'violet', '700', below(.6)),
    15: ('idol', 'stone', 'red', '700', eyes((.25, .45))),
    16: ('totem', 'sand', 'red', '700', bands(5)),
    17: ('link', 'gold', 'red', '700', ring(.6)),
    18: ('ghost', 'violet', 'bone', '700', lambda u, r, t: 'b' if .18 < r < .42 and abs(u) < .4 else 'a'),
    19: ('star', 'gold', 'steel', '700', below(.62)),
    20: ('jelly', 'pink', 'violet', '077', below(.4)),
    21: ('trooper', 'steel', 'red', '700', lambda u, r, t: 'b' if r < .2 or .45 < r < .55 else 'a'),
    22: ('clam', 'rose', 'bone', '700', lambda u, r, t: 'b' if .42 < r < .68 else 'a'),
    23: ('strider', 'green', 'gold', '700', lambda u, r, t: 'b' if r < .45 and abs(u) < .35 else 'a'),
    24: ('strider', 'green', 'gold', '700', lambda u, r, t: 'b' if r < .45 and abs(u) < .35 else 'a'),
    25: ('dragon', 'red', 'gold', '770', lambda u, r, t: 'b' if r < .32 and abs(u) > .3 or r > .78 else 'a'),
    26: ('dragon part', 'red', 'gold', '770', below(.72)),
    27: ('tower', 'blue', 'ice', '770', middle(.35)),
    28: ('giant', 'steel', 'blue', '700', lambda u, r, t: 'b' if .3 < r < .58 and abs(u) < .55 else 'a'),
    29: ('fighter', 'violet', 'gold', '700', ring(.4)),
    30: ('idol', 'stone', 'red', '700', eyes((.25, .45))),
    31: ('beast', 'wood', 'red', '770', lambda u, r, t: 'b' if r < .3 and abs(u) < .4 else 'a'),
    32: ('jester', 'bone', 'red', '700', lambda u, r, t: 'b' if r < .3 or r > .82 else 'a'),
    33: ('column', 'bone', 'gold', '700', lambda u, r, t: 'b' if r < .15 else 'a'),
    34: ('stump', 'wood', 'sand', '700', lambda u, r, t: 'b' if r < .35 else 'a'),
    35: ('wasp', 'gold', 'teal', '700', lambda u, r, t: 'b' if abs(u) > .35 else 'a'),
    36: ('trooper', 'teal', 'orange', '700', lambda u, r, t: 'b' if r < .2 or .45 < r < .55 else 'a'),
    37: ('wizard', 'violet', 'gold', '700', lambda u, r, t: 'b' if abs(u) < .22 and r > .25 else 'a'),
    38: ('disc', 'steel', 'blue', '700', ring(.75)),
    39: ('pillar', 'sand', 'wood', '700', lambda u, r, t: 'b' if r < .07 else 'a'),
    40: ('medusa', 'teal', 'bone', '700', lambda u, r, t: 'b' if r < .42 and abs(u) > .25 or .82 < r else 'a'),
    41: ('medusa part', 'teal', 'bone', '700', below(.75)),
    42: ('rocks', 'stone', 'moss', '700', below(.6)),
    43: ('glider', 'teal', 'orange', '700', BIRD),
    44: ('disc', 'gold', 'red', '700', ring(.75)),
    45: ('strider', 'orange', 'violet', '700', lambda u, r, t: 'b' if r < .45 and abs(u) < .35 else 'a'),
    46: ('changer', 'orange', 'violet', '700', ring(.6)),
    47: ('spore', 'pink', 'gold', '700', ring(.5)),
    48: ('dome', 'stone', 'teal', '700', below(.6)),
    49: ('mushroom', 'red', 'bone', '770', below(.45)),
    50: ('crystal', 'ice', 'violet', '077', None),
    51: ('face', 'skin', 'red', '700', eyes((.38, .52), .1, .6)),
    52: ('face', 'skin', 'red', '700', eyes((.38, .52), .1, .6)),
    53: ('face', 'skin', 'red', '700', eyes((.38, .52), .1, .6)),
    54: ('face', 'skin', 'red', '700', eyes((.38, .52), .1, .6)),
    55: ('shell', 'moss', 'gold', '700', below(.72)),
    56: ('disc', 'steel', 'red', '700', ring(.75)),
    57: ('dark harrier', 'dark', 'red', '700', lambda u, r, t: 'b' if r < .22 or .48 < r < .56 else 'a'),
}


def dressed(head, neck, waist, gun=(14, 24), side=.55):
    """A pose by its rows, 0 to 40: hair to `head`, skin to `neck`, a red jacket to `waist`,
    blue legs. The gun is at the right in the rows `gun`."""
    def look(u, r, t):
        y = r * 40
        if y < head:
            return 13 if t > .4 else 15
        if y < neck:
            return 15
        if gun[0] <= y < gun[1] and u > side:
            return 14 if t > .8 else 12 if t > .45 else 10
        if y < waist:
            return 'a'
        return 12 if t > .8 else 11 if t > .35 else 10
    return look


def lying(turn):
    """On the ground: the jacket to the left of a line, the legs to the right."""
    return lambda u, r, t: 'a' if u < turn else 12 if t > .8 else 11 if t > .35 else 10


FLY, RUN, STAND = dressed(6, 8, 17), dressed(6, 8, 16.5), dressed(5, 7.5, 15, (15, 21), .45)
POSES = [FLY] * 5 + [RUN] * 4 + [
    dressed(11, 13, 24, (10, 20)), dressed(3, 9, 24, (17, 26), .5), lying(.1), lying(.35), dressed(9, 13, 22, (16, 24), .6),
    STAND, STAND, STAND, STAND, dressed(6, 8, 17), lying(-.35), dressed(5, 7.5, 17, (5, 40), .5)]
PLAYER = {
    'palette': [(0, 0, 0), (1, 0, 0), (2, 1, 1), (7, 0, 7), (2, 0, 0), (3, 0, 0), (5, 0, 0), (6, 1, 0), (7, 2, 1), (7, 3, 2),
                (0, 0, 2), (0, 1, 4), (1, 3, 6), (7, 6, 2), (6, 7, 7), (7, 5, 3)],
}


def BOARD(u, r, t):
    return 12 if r < .5 else 11


SCREEN = None
