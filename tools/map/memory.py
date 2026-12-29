"""The memory of the running original, with the place on disk of every byte that comes from there."""
import disk

CODE, STAGE, STAGE_SIZE = 0x6A00, 0x8565, 0x18CC
STAGES, STAGE_COUNT = 0xAEDD, 27


class Memory:
    def __init__(self):
        self.b = bytearray(65536)
        self.at = [None] * 65536

    def put(self, address, number, parts):
        for offset, length in parts:
            self.b[address:address + length] = disk.image(number)[offset:offset + length]
            self.at[address:address + length] = [(number, offset + i) for i in range(length)]
            address += length

    def word(self, a):
        return self.b[a] | self.b[a + 1] << 8

    def pieces(self, a, n):
        out = []
        for number, offset in self.at[a:a + n]:
            if out and out[-1]['file'] == number and out[-1]['offset'] + out[-1]['length'] == offset:
                out[-1]['length'] += 1
            else:
                out.append({'file': number, 'offset': offset, 'length': 1})
        return out


def raw(track, count):
    """The places of `count` sectors of side B from sector 1 of a track."""
    table = disk.sectors(2)
    return disk.join([table[(track + i // 9, 1 + i % 9)] for i in range(count)])


def code():
    m = Memory()
    parts = disk.file_parts('CODE')
    m.put(CODE, 1, disk.cut(parts, 128, 37824))
    return m


def record(m, n):
    a = STAGES + 12 * n
    t = m.word(a + 6)
    return {'boss_rush': m.b[a], 'boss': m.b[a + 1], 'sky': m.b[a + 2], 'ground': m.b[a + 3],
            'horizon': m.word(a + 4), 'text': t, 'size': m.word(a + 8), 'track': m.b[a + 10],
            'sectors': 9 * m.b[a + 11] + 9}


def stage(n):
    m = code()
    r = record(m, n)
    count = min(r['sectors'], 8 if r['track'] == 39 else 99, 13)
    m.put(STAGE, 2, disk.cut(raw(r['track'], count), 0, min(STAGE_SIZE, count * 512)))
    return m, r


WIDTHS = [1, 2, 3, 4, 5, 6, 6, 8]


def types(m):
    """[(list address, flags, hits, [(limit, width in bytes, height, address)])]"""
    a, end, out = STAGE + 8, 0xFFFF, []
    end = min(m.word(STAGE), m.word(STAGE + 2), m.word(STAGE + 4))
    while a < end:
        p = m.word(a)
        if not 0x8000 <= p < STAGE + STAGE_SIZE:
            break
        end = min(end, p) if p > a else end
        sizes, q = [], p
        while True:
            limit, code_, height, pic = m.b[q], m.b[q + 1], m.b[q + 2], m.word(q + 3)
            if code_ > 7 or height == 0:
                break
            sizes.append((limit, WIDTHS[code_], height, pic))
            q += 5
            if limit == 0:
                break
        if not sizes:
            break
        out.append((p, m.b[a + 2], m.b[a + 3], sizes))
        a += 4
    return out
