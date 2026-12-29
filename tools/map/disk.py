"""The original disk images as sectors, with the place of each byte in the image."""
import os
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
NAMES = {1: 'Space Harrier 2 - Side A.dsk', 2: 'Space Harrier 2 - Side B.dsk'}


def image(number):
    with open(os.path.join(ROOT, 'original', NAMES[number]), 'rb') as f:
        return f.read()


def sectors(number):
    """{(track, id): (offset in the image, length)} for the sectors that have data."""
    data, at, out = image(number), 256, {}
    for t in range(data[48] * data[49]):
        size = data[52 + t] * 256
        if not size:
            continue
        head, place = data[at:at + 256], at + 256
        for s in range(head[21]):
            info = head[24 + 8 * s:32 + 8 * s]
            length = info[6] + 256 * info[7]
            out[(info[0], info[2])] = (place, length)
            place += length
        at += size
    return out


def join(parts):
    """Joins the pieces that are next to each other."""
    out = []
    for offset, length in parts:
        if out and sum(out[-1]) == offset:
            out[-1][1] += length
        else:
            out.append([offset, length])
    return [tuple(p) for p in out]


def cut(parts, start, length):
    """The pieces of `length` bytes from `start` of the data that `parts` has."""
    out = []
    for offset, size in parts:
        if start >= size:
            start -= size
            continue
        take = min(size - start, length)
        if take:
            out.append((offset + start, take))
        length -= take
        start = 0
    if length:
        raise ValueError('the data is too short')
    return join(out)


def file_parts(name):
    """The sectors of a +3DOS file of side A, with its 128-byte header."""
    data, table = image(1), sectors(1)
    order = [table[(t, s)] for t in range(1, 40) for s in range(1, 10)]
    entries = {}
    for o, n in order[:4]:
        for e in range(0, n, 32):
            x = data[o + e:o + e + 32]
            if x[0] < 16 and x[1:12].replace(b' ', b'').decode('latin1') == name:
                entries[x[12]] = x
    out = []
    for extent in sorted(entries):
        for block in entries[extent][16:]:
            if block:
                out += order[2 * block:2 * block + 2]
    return out


def get(number, parts):
    data = image(number)
    return b''.join(data[o:o + n] for o, n in parts)


def raw_a(track, count):
    """The places of `count` sectors of side A from sector 1 of a track."""
    table = sectors(1)
    return join([table[(track + i // 9, 1 + i % 9)] for i in range(count)])
