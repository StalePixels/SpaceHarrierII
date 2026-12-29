"""Decodes every item of map.json from the disk images alone, and lists the bytes in no item.

Pictures go to build/map/items/ as one sheet for each group."""
import json, os, sys
import disk

items = json.load(open(os.path.join(disk.HERE, 'map.json')))
images = {1: disk.image(1), 2: disk.image(2)}
used = {n: bytearray(len(d)) for n, d in images.items()}
errors, groups = [], {}


def bits(data, width, height):
    return [[data[y * width + (x >> 3)] >> (7 - x % 8) & 1 for x in range(8 * width)] for y in range(height)]


for item in items:
    data = b''
    for p in item['pieces']:
        o, n = p['offset'], p['length']
        if o < 0 or o + n > len(images[p['file']]):
            errors.append(f"{item['id']}: outside the file")
        data += images[p['file']][o:o + n]
        used[p['file']][o:o + n] = b'\1' * n
    if item['kind'] in ('bitmap', 'font'):
        w, h = item['width_bytes'], item['height'] * item.get('count', 1)
        if len(data) != w * h:
            errors.append(f"{item['id']}: {len(data)} bytes for {w} x {h}")
        else:
            groups.setdefault(item['id'].split('/')[0], []).append(bits(data, w, h))
    elif item['kind'] == 'sizes':
        limits = data[::5]  # stage 21's boss stays beyond z 55, and its list ends there
        if limits[-1] not in (0, 55):
            errors.append(f"{item['id']}: the last size has a limit")

if '--sheets' in sys.argv:
    from PIL import Image
    out = os.path.join(disk.ROOT, 'build', 'map', 'items')
    os.makedirs(out, exist_ok=True)
    for name, pictures in groups.items():
        im, x, y, tall = Image.new('L', (800, 1600), 100), 0, 0, 0
        for p in pictures:
            if x + len(p[0]) > 800:
                x, y, tall = 0, y + tall + 2, 0
            for r, row in enumerate(p):
                for c, v in enumerate(row):
                    if y + r < 1600:
                        im.putpixel((x + c, y + r), 255 * v)
            x, tall = x + len(p[0]) + 2, max(tall, len(p))
        im.crop((0, 0, 800, min(1600, y + tall))).save(f'{out}/{name}.png')

for number, image in images.items():
    free, at = [], 0
    names = {}
    for (track, sector), (o, n) in sorted(disk.sectors(number).items()):
        run = [i for i in range(o, o + n) if not used[number][i]]
        if run and len(set(image[o:o + n])) > 1:
            names[(track, sector)] = (len(run), run[0] - o)
    total = sum(v[0] for v in names.values())
    print(f'side {"AB"[number - 1]}: {total} bytes in no item, in sectors with data')
    for (track, sector), (n, first) in names.items():
        if n > 40:
            print(f'  track {track} sector {sector}: {n} bytes from {first}')
print('\n'.join(errors) or f'{len(items)} items, no error')
sys.exit(bool(errors))
