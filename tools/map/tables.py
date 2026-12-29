"""Writes gfx/pictures.json and src/things/objects.h from the map.

Every picture of the original is in the tables once, however many stages have it. A group
is what one stage adds to those before it. objects.h has numbers only: which picture each
type of each stage shows at each size."""
import hashlib, json, os
import disk
import memory as M

ROOT = disk.ROOT
PAGE_CODE, PAGE_STAGE, PAGE_WORK = 48, 53, 54      # the program, a stage, finished pictures
WORK_PAGES = 6

regions, groups, pictures = [], [], []
m = M.code()
regions.append({'name': 'code', 'page': PAGE_CODE, 'first': '0x6A00', 'pieces': m.pieces(0x6A00, 37824)})


def picture(id_, region, address, width, height, set_, kind='bitmap', **more):
    pictures.append({'id': id_, 'region': region, 'address': f'0x{address:04X}', 'kind': kind,
                     'width_bytes': width, 'height': height, **more, 'sets': [set_]})


sets = [{'name': 'screen', 'first': 0, 'count': 224}, {'name': 'thing', 'first': 0, 'count': 16}]

# everything of the program
for n in range(21):
    picture(f'player/pose{n}', 'code', m.word(0xCF1F + 4 * n), 3, 40, 'thing')
for n in range(3):
    picture(f'player/board{n}', 'code', 0xDA31 + 35 * n, 5, 7, 'thing')
picture('front/font', 'code', 0xD389, 1, 8, 'screen', 'font', count=68)
picture('front/horizon', 'code', 0xD6F9, 1, 8, 'screen', 'font', count=103)
picture('front/room', 'code', 0xDA9A, 1, 8, 'screen', 'font', count=76)
for n in range(2):
    picture(f'front/panel{n}', 'code', 0xE600 + 768 * n, 8, 96, 'screen')

# the things
seen, objects, by_stage, order, places = {}, {}, [], [], []
common = []
for n in range(M.STAGE_COUNT):
    s, r = M.stage(n)
    new, row = [], []
    kinds = M.types(s)
    for t, (address, flags, hits, sizes) in enumerate(kinds):
        key = []
        for k, (limit, width, height, at) in enumerate(sizes):
            if at < M.CODE:             # an address in the original that leads to no picture
                print('stage', n, 'type', t, 'size', k, 'of', len(sizes), hex(at), width, height)
                limit, (width, height, at) = limit, sizes[k - 1][1:]
            data = bytes(s.b[at:at + width * height])
            h = (width, height, hashlib.md5(data).hexdigest())
            if h not in seen:
                seen[h] = None
                new.append((h, at))
            key.append((limit, h))
        key = tuple(key)
        if key not in objects:
            objects[key] = len(objects)
        row.append(objects[key])
    by_stage.append(row)
    parts = s.pieces(M.STAGE, r['size'])
    assert len(parts) < 3
    places.append((parts[0]['offset'], parts[0]['length'], parts[1]['offset'] if len(parts) > 1 else 0, r['size']))
    if new:
        name = f's{n}'
        here = [x for x in new if x[1] >= M.STAGE]
        for h, at in new:
            group = 'common' if at < M.STAGE else name
            seen[h] = f'{group}/p{at:04X}h{h[1]}'
            order.append((seen[h], 'code' if at < M.STAGE else name, at, h[0], h[1]))
        if here:
            regions.append({'name': name, 'page': PAGE_STAGE, 'first': '0x8565',
                            'pieces': s.pieces(M.STAGE, r['size'])})
order.sort(key=lambda o: not o[0].startswith('common'))
for id_, region, at, width, height in order:
    picture(id_, region, at, width, height, 'thing')

by_id = {p['id']: i for i, p in enumerate(pictures)}
for prefix in dict.fromkeys(p['id'].split('/')[0] for p in pictures):
    mine = [p for p in pictures if p['id'].startswith(prefix + '/')]
    size = sum(p['width_bytes'] * 8 * p['height'] * p.get('count', 1) for p in mine)
    groups.append({'name': prefix, 'region': mine[0]['region'], 'page': PAGE_WORK, 'pages': WORK_PAGES, 'pictures': [prefix]})
    if size > 8192 * WORK_PAGES - 4000:
        print('large group', prefix, size)

out = {'regions': regions, 'groups': groups, 'sets': sets, 'pictures': pictures, 'data': []}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n' + ',\n'.join(f' "{k}": [\n' + ',\n'.join('  ' + json.dumps(x) for x in v) + '\n ]' for k, v in out.items()) + '\n}\n')

# objects.h
driver = disk.cut(disk.raw_a(37, 27), 0, 12080)
first = by_id[order[0][0]]
lines = ['/* Written by tools/map/tables.py. */', '#ifndef OBJECTS_H', '#define OBJECTS_H', '',
         f'#define OBJECTS       {len(objects)}', f'#define THING_IMAGES  {len(order)}',
         f'#define PIC_FIRST_THING {first}         /* its number in pics.h */', '']
at, firsts, flat = 0, [], []
for key in objects:
    firsts.append(len(flat))
    flat += [[o[0] for o in order].index(seen[h]) for limit, h in key]
# two sizes are made between two of the original, from the larger one, when the thing keeps
# its shape: not for things that turn or change
CHANGES = {13, 23, 38, 44, 46, 50, 51, 52, 53, 54, 55, 56}
smaller = [0] * len(order)
index = {o[0]: i for i, o in enumerate(order)}
for n, key in enumerate(objects):
    last = len(key) - (1 if n in (23, 51, 52, 53, 54) else 0)
    for (_, a), (_, b) in zip(key[:last], key[1:last]):
        if (n not in CHANGES or n in (23, 51, 52, 53, 54)) and a[0] <= b[0] and b[1] - a[1] > 2 and n != 31:
            smaller[index[seen[b]]] = smaller[index[seen[b]]] or a[1]
lines += ['#ifdef OBJECTS_DATA', '/* the first entry of each object in object_images */',
          'const uint16_t object_first[] = { ' + ', '.join(map(str, firsts)) + ' };',
          '/* the picture of each size, from the farthest, less the first picture of a thing */',
          'const uint16_t object_images[] = { ' + ', '.join(map(str, flat)) + ' };',
          '/* the height of the smaller picture before it, for the sizes between. 0: there are none */',
          'const uint8_t thing_smaller[] = { ' + ', '.join(map(str, smaller)) + ' };',
          '/* the object of each type of each record of the stage table */',
          f'const uint8_t stage_objects[{len(by_stage)}][16] = {{']
lines += ['    { ' + ', '.join(map(str, row)) + ' },' for row in by_stage]
gnames = [g['name'] for g in groups if g['name'] not in ('player', 'front')]
lines += ['};', '#endif', '', '#ifdef OBJECTS_GROUPS', '/* the groups of the things, and how many pictures each has */',
          'const uint8_t thing_groups[] = { ' + ', '.join('GROUP_' + g.upper() for g in gnames) + ' };',
          'const uint8_t thing_counts[] = { ' + ', '.join(str(sum(p['id'].startswith(g + '/') for p in pictures)) for g in gnames) + ' };',
          '/* where the data of each record is on side B: the first place, its length, the second place */',
          'typedef struct { uint32_t at; uint16_t length; uint32_t then; uint16_t size; } stage_place_t;',
          f'const stage_place_t stage_places[{len(places)}] = {{'] + [f'    {{ {a}UL, {n}, {b}UL, {t} }},' for a, n, b, t in places] + ['};',
          '/* and the sound driver on side A */', f'#define DRIVER_PLACES {len(driver)}',
          'typedef struct { uint32_t at; uint16_t length; } driver_place_t;',
          'const driver_place_t driver_places[] = { ' + ', '.join(f'{{ {o}UL, {n} }}' for o, n in driver) + ' };',
          '#endif', '', f'#define THING_GROUPS  {len(gnames)}', '', '#endif']
os.makedirs(os.path.join(ROOT, 'src', 'things'), exist_ok=True)
text = '\n'.join(lines)
import textwrap
text = '\n'.join('\n'.join(textwrap.wrap(l, 110, subsequent_indent='    ')) if len(l) > 110 else l for l in text.split('\n'))
open(os.path.join(ROOT, 'src', 'things', 'objects.h'), 'w').write(text + '\n')
# for the painter: the objects by name
json.dump({'objects': [[seen[h] for limit, h in key] for key in objects], 'stages': by_stage},
          open(os.path.join(ROOT, 'tools', 'map', 'objects.json'), 'w'))
# the pictures of a group must be in the order of `order`
assert [p['id'] for p in pictures[first:]] == [o[0] for o in order]
runs = [k for i, k in enumerate(o[0].split('/')[0] for o in order) if i == 0 or k != order[i - 1][0].split('/')[0]]
print(len(pictures), 'pictures', len(objects), 'objects', len(groups), 'groups',)
assert runs == gnames, runs
