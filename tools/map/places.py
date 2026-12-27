#!/usr/bin/env python3
"""Writes tools/map/map.json: what each part of the original file is.

The places are here as addresses in the original's memory. disk.py turns them
into offsets in the file.
"""
import json
import os

from disk import FILES, RAW, ROOT, TRACKS
from orig import DICT4, DICT6, SRC

items = []


def pieces(offsets):
    out = []
    for o in offsets:
        if out and out[-1]['offset'] + out[-1]['length'] == o:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': o, 'length': 1})
    return out


def item(name, kind, offsets, **more):
    items.append({'id': name, 'kind': kind, 'pieces': pieces(list(offsets)), **more})


def memory(name, kind, first, end, **more):
    """Bytes first to end - 1 of memory, from CODE1, CODE2 or CODE3."""
    item(name, kind, SRC[first:end], address='0x%04X' % first, **more)


# --- the disk ---
item('disk/head', 'header', range(0, 256))
at = 256
for t in TRACKS:
    item('disk/track%02d' % t, 'header', range(at, at + 256))
    at += RAW[52 + t] * 256
item('disk/track00-sectors', 'unused', [o for p, n in TRACKS[0].values() for o in range(p, p + n)])
item('disk/directory', 'directory', [o for s in (1, 2, 3, 4) for o in range(TRACKS[1][s][0], TRACKS[1][s][0] + 512)])

# --- the files, apart from the three that make the memory of the game ---
for name in FILES:
    item('files/%s-head' % name.lower().replace('.bin', ''), 'header', FILES[name][:128])
item('loader/basic', 'code', FILES['DISK'][128:], used_by='the Loader of the +3')
item('loader/lcc', 'code', FILES['LCC'][128:], address='0xE8CF', used_by='the BASIC loader. Not needed: see docs/map.md')
item('loading/screen', 'screen', FILES['SCRAB.BIN'][128:128 + 6912], address='0x4000')
item('words/a-o', 'words', DICT4, address='0xC000', bank=4, used_by='0xA61B')
item('words/p-z', 'words', DICT6, address='0xC000', bank=6, used_by='0xA61B')

# --- CODE1 and CODE2 ---
memory('code/library', 'code', 0x639C, 0x89CD)
memory('code/game', 'code', 0x89D0, 0xADA0)
STATE = [('state/game', 0xADA0), ('state/move', 0xADFE), ('state/levels', 0xAE0F), ('state/search', 0xAE20),
         ('state/lengths', 0xAE21), ('state/place', 0xAE41), ('state/scores', 0xAE5A), ('state/lines', 0xAE76),
         ('state/line-places', 0xAED1), ('state/board', 0xAF0F), ('state/premium-list', 0xB0D1),
         ('state/premiums', 0xB0DC), ('state/best', 0xB194), ('state/words', 0xB1A1), ('state/letters', 0xB1CE),
         ('state/values', 0xB1E9), ('state/bag', 0xB204), ('state/bag-now', 0xB21F), ('state/on-board', 0xB255),
         ('state/bonus', 0xB270), ('state/penalty', 0xB28B), ('state/bag-count', 0xB2A6), ('state/word', 0xB2A9),
         ('state/index', 0xB2FD), ('state/windows', 0xB333), ('state/title', 0xB352), ('state/delay', 0xB363),
         ('endings/list', 0xB380), ('endings/sets', 0xB543), ('state/library', 0xBC02), ('', 0xBC34)]
for (name, first), (_, end) in zip(STATE, STATE[1:]):
    memory(name, 'endings' if name == 'endings/list' else 'sets' if name == 'endings/sets' else 'data', first, end)

# --- CODE3 ---
for name, kind, first, end, more in [
        ('objects/base', 'data', 0xC000, 0xC09E, {}),
        ('objects/list', 'objects', 0xC09E, 0xC0D8, {'count': 13, 'size': 4}),
        ('board/glyphs', 'glyphs', 0xC0D8, 0xC8D8, {'count': 102, 'width': 10, 'height': 10}),
        ('objects/windows', 'windows', 0xC8D8, 0xC9D0, {'count': 22, 'size': 11}),
        ('objects/map5', 'data', 0xC9D0, 0xCA2E, {}),
        ('objects/buffers', 'texts', 0xCA2E, 0xCB1F, {'count': 16}),
        ('objects/prompts', 'data', 0xCB1F, 0xCBD9, {'count': 30, 'size': 6}),
        ('objects/filters', 'data', 0xCBD9, 0xCC1B, {'count': 10, 'size': 6}),
        ('objects/messages', 'messages', 0xCC1B, 0xD33A, {'count': 97}),
        ('text/glyphs', 'glyphs', 0xD33A, 0xD592, {'count': 74, 'width': 6, 'height': 8}),
        ('objects/map10', 'data', 0xD592, 0xD599, {}),
        ('objects/map11', 'data', 0xD599, 0xD5E0, {}),
        ('title/glyphs', 'glyphs', 0xD5E0, 0xDDA4, {'count': 33, 'width': 20, 'height': 20}),
        ('objects/rest', 'unused', 0xDDA4, 0x10000, {})]:
    memory(name, kind, first, end, **more)

with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
print(len(items), 'items')
