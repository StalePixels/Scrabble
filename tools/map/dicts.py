#!/usr/bin/env python3
"""Writes the two banks of the dictionary to build/map/, for test/host/replay.c."""
import os

from orig import BANK4, BANK6, OUT

os.makedirs(OUT, exist_ok=True)
for name, bank in (('dict1.bin', BANK4), ('dict2.bin', BANK6)):
    with open(os.path.join(OUT, name), 'wb') as f:
        f.write(bank)
