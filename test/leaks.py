#!/usr/bin/env python3
"""usage: leaks.py FILE...   says which files hold a part of the original

It looks for every run of 12 bytes of the original's own files that is not
plain filling, and prints how many of a file's bytes are in such a run.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools', 'map'))
from disk import FILES, data                                    # noqa: E402

N = 12
known = {}
for name, offsets in FILES.items():
    b = data(offsets[128:])
    for i in range(len(b) - N):
        run = b[i:i + N]
        if len(set(run)) > 5:
            known.setdefault(run, name)
bad = 0
for path in sys.argv[1:]:
    b, hits, at = open(path, 'rb').read(), [], 0
    while at < len(b) - N:
        name = known.get(b[at:at + N])
        if name:
            hits.append((at, name))
            at += N
        else:
            at += 1
    if hits:
        bad += 1
        print('%s: %d runs, first at %d from %s: %r' % (path, len(hits), hits[0][0], hits[0][1], b[hits[0][0]:hits[0][0] + N]))
print(len(sys.argv) - 1, 'files,', bad, 'with a part of the original')
sys.exit(bad != 0)
