"""usage: where.py MAP ADDRESS...   the function that each address is in, for main memory and each bank"""
import re
import sys
names = []
for l in open(sys.argv[1]):
    m = re.match(r'(_\w+|asm_\w+|sp_\w+|l_\w+)\s+= \$(\w+) ; addr, \w+, \w*, \w*, (\w+)', l)
    if m:
        names.append((int(m[2], 16), m[1], m[3]))
for a in sys.argv[2:]:
    n = int(a, 16)
    best = {}
    for v, name, sec in names:
        if v & 0xFFFF <= n and (n < 0xC000) == (v < 0xC000):
            k = 'main' if v < 0xC000 else hex(v >> 16)
            if k not in best or best[k][0] < v & 0xFFFF:
                best[k] = (v & 0xFFFF, name)
    print(a, ' '.join('%s:%s+%d' % (k, b[1], n - b[0]) for k, b in best.items()))
