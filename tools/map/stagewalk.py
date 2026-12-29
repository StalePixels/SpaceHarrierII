"""Walks the data of one stage from its header: every range that the game can reach."""
import memory as M


def walk(m, record):
    """Returns ([(kind, name, address, length, extra)], [errors])."""
    b, w, out, bad = m.b, m.word, [], []
    end = M.STAGE + record['size']
    script, spawns, steps = w(M.STAGE), w(M.STAGE + 2), w(M.STAGE + 4)
    kinds = M.types(m)
    out.append(('pointers', 'header', M.STAGE, 8 + 4 * len(kinds), {}))
    pictures, lists = {}, {}
    for n, (address, flags, hits, sizes) in enumerate(kinds):
        lists.setdefault(address, (n, sizes))
        for limit, width, height, picture in sizes:
            if picture >= M.STAGE:
                pictures.setdefault((picture, width, height), n)
    for address, (n, sizes) in lists.items():
        out.append(('sizes', f'type{n}', address, 5 * len(sizes), {}))
    for (address, width, height), n in sorted(pictures.items()):
        if address + width * height > end:
            bad.append(f'picture {address:04X} of type {n} ends after the data')
        out.append(('bitmap', f'type{n}-{address:04X}', address, width * height, {'width_bytes': width, 'height': height}))
    # the script. 0xFE ends it in a bonus stage only. A boss entry ends the others:
    # the word after it is the list of the boss, for the bosses that read one
    used, a, boss = {}, script, None
    while True:
        c = b[a]
        if c < 0x80:
            a += 1
        elif c >= 0xE0:
            a += 1
            if c & 0x1F == 0x1E and not record['boss_rush']:
                break
            if c & 0x1F not in (3, 0x1E):
                if script <= w(a) < a:
                    boss = w(a)
                    a += 2
                break
        else:
            kind, item = c & (0x3F if c < 0xC0 else 0x1F), b[a + 1]
            if kind >= len(kinds):
                bad.append(f'script {a:04X}: type {kind} is not there')
            if c >= 0xC0:
                used[item] = kind
            a += 2
        if a >= end:
            bad.append('the script does not end')
            break
    out.append(('script', 'script', script, a - script, {}))
    # the spawns of the enemies, their paths, and the steps of those
    if used:
        out.append(('spawns', 'spawns', spawns, 8 * (max(used) + 1), {}))
    paths, todo, seen, most = [], [w(spawns + 8 * n + 4) for n in used], set(), -1
    while todo:
        first = p = todo.pop()
        if p in seen:
            continue
        while p not in seen:
            seen.add(p)
            c, size, go = b[p], 1, True
            if c == 0xFF:
                go = False
            elif c in (0xF9, 0xF5):
                todo.append(w(p + 1))
                size, go = 3, c == 0xF9
            elif c < 0xF3:
                if c >= 0xF0:
                    bad.append(f'path {p:04X}: step {c:02X}')
                most, size = max(most, c), 2
            if p + size > end:
                bad.append(f'path {p:04X} runs out of the data')
                break
            seen.update(range(p, p + size))
            p += size
            if not go:
                break
        paths.append((first, p))
    run = None
    for p in sorted(seen) + [None]:
        if run and p == run[1]:
            run[1] += 1
        else:
            if run:
                out.append(('path', f'path-{run[0]:04X}', run[0], run[1] - run[0], {}))
            run = [p, p + 1] if p is not None else None
    if most >= 0:
        out.append(('steps', 'steps', steps, 4 * (most + 1), {}))
    return out, bad, {'spawns': spawns, 'steps': steps, 'used': used, 'boss': boss, 'types': kinds, 'script': script, 'script_end': a}
