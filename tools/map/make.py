"""Writes map.json: every item of the two disk sides, with its place and its address."""
import json, os
import disk
import memory as M
import stagewalk

items = []


def add(id_, kind, pieces, address=None, **more):
    item = {'id': id_, 'kind': kind, 'pieces': pieces}
    if address is not None:
        item['address'] = f'0x{address:04X}'
    item.update(more)
    items.append(item)


def on(number, parts):
    return [{'file': number, 'offset': o, 'length': n} for o, n in parts]


# side A: the +3DOS files
for name in ('DISK', 'PICTURE', 'CODE'):
    parts = disk.file_parts(name)
    add(f'files/{name.lower()}-header', 'header', on(1, disk.cut(parts, 0, 128)))
add('files/basic', 'basic', on(1, disk.cut(disk.file_parts('DISK'), 128, 106)))
add('files/directory', 'directory', on(1, disk.raw_a(1, 4)))
add('loading/screen', 'screen', on(1, disk.cut(disk.file_parts('PICTURE'), 128, 6912)), 0x4000)
add('music/driver', 'code', on(1, disk.cut(disk.raw_a(37, 27), 0, 12080)), 0xC000)

# the program
m = M.code()


def mem(id_, kind, address, length, **more):
    add(id_, kind, m.pieces(address, length), address, **more)


mem('code/start', 'code', 0x6A00, 0x100)
for n in range(21):
    mask, picture = m.word(0xCF1D + 4 * n), m.word(0xCF1F + 4 * n)
    mem(f'player/pose{n}', 'bitmap', picture, 120, width_bytes=3, height=40)
    mem(f'player/pose{n}-mask', 'bitmap', mask, 120, width_bytes=3, height=40)
seen = set()
for n in range(5):
    for limit, width, height, picture in M.types(M.stage(0)[0])[n][3]:
        if picture not in seen:
            seen.add(picture)
            mem(f'common/type{n}-{picture:04X}', 'bitmap', picture, width * height, width_bytes=width, height=height)
mem('code/engine', 'code', 0x9E98, M.STAGES - 0x9E98)
mem('tables/stages', 'table', M.STAGES, 12 * M.STAGE_COUNT)
mem('code/engine2', 'code', M.STAGES + 12 * M.STAGE_COUNT, 0xCBD7 - M.STAGES - 12 * M.STAGE_COUNT)
mem('tables/state', 'variables', 0xCBD7, 0xCF1D - 0xCBD7)
mem('tables/poses', 'table', 0xCF1D, 84)
mem('tables/running', 'table', 0xCF71, 8)
mem('tables/rows', 'table', 0xCF79, 384)
mem('tables/ground', 'variables', 0xD0F9, 0xD1F9 - 0xD0F9)
mem('tables/phases', 'table', 0xD1F9, 16)
mem('tables/buffer-rows', 'variables', 0xD209, 384)
mem('fonts/main', 'font', 0xD389, 0xD5A9 - 0xD389, width_bytes=1, height=8, count=68)
for n in range(14):
    mem(f'horizon/map{n}', 'tilemap', 0xD5A9 + 24 * n, 24, width=24, height=1, tiles='horizon/tiles')
mem('horizon/tiles', 'font', 0xD6F9, 824, width_bytes=1, height=8, count=103)
for n in range(3):
    mem(f'player/board{n}', 'bitmap', 0xDA31 + 35 * n, 35, width_bytes=5, height=7)
mem('title/tiles', 'font', 0xDA9A, 608, width_bytes=1, height=8, count=76)
mem('panel/picture', 'bitmap', 0xE600, 1536, width_bytes=8, height=192)
mem('panel/colours', 'attributes', 0xEC00, 192)
mem('tables/perspective', 'table', 0xEF00, 128)
mem('ground/phases', 'table', 0xF200, 512)
mem('ground/stripes', 'bitmap', 0xF400, 2048, width_bytes=32, height=64)
mem('tables/outline', 'table', 0xFC00, 256)
mem('tables/stripe-shifts', 'table', 0xFD00, 128)

# side B
done = {}
for n in range(M.STAGE_COUNT):
    s, r = M.stage(n)
    found, bad, info = stagewalk.walk(s, r)
    if bad:
        raise SystemExit(f'stage {n}: {bad}')
    for kind, name, address, length, more in found:
        add(f'stage{n}/{name}', kind, s.pieces(address, length), address, **more)
    if n == 26:
        add('stage26/story', 'texts', s.pieces(0x89EF, 922), 0x89EF)

with open(os.path.join(disk.HERE, 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
print(len(items), 'items')
