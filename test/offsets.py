"""Writes the places of the fields of world and of a thing for the Lua tests: offsets.lua.
The compiler for the Next leaves no gaps between fields."""
import re, sys

text = re.sub(r'/\*.*?\*/', '', open('src/rules/rules.h').read(), flags=re.S)
size = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2}
out = []
for name in ('thing_t', 'world_t'):
    body = re.search(r'typedef struct \{([^}]*)\} ' + name, text).group(1)
    at = 0
    for kind, names in re.findall(r'(\w+_t) ([^;]+);', body):
        for f in names.split(','):
            f, n = re.match(r'\s*(\w+)(?:\[(\d+)\])?', f).groups()
            out.append(f'{name[:-2]}_{f} = {at}')
            at += size[kind] * int(n or 1)
    out.append(f'{name[:-2]}_bytes = {at}')
open(sys.argv[1], 'w').write('\n'.join(out) + '\n')
