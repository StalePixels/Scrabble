#!/usr/bin/env python3
"""Writes gfx/pictures.json from the places in the original."""
import json
import os

from disk import ROOT
from orig import DICT4, DICT6, MEM, RAW, SRC


def pieces(offsets):
    out = []
    for o in offsets:
        if out and out[-1]['offset'] + out[-1]['length'] == o:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': o, 'length': 1})
    return out


def region(name, page, first, offsets):
    return {'name': name, 'page': page, 'first': '0x%04X' % first, 'pieces': pieces(offsets)}


def memory(first, end):
    for a in range(first, end):
        assert RAW[SRC[a]] == MEM[a]
    return SRC[first:end]


def font(name, address, width_bytes, height, count, sets):
    return {'id': name, 'region': 'glyphs', 'address': '0x%04X' % address, 'kind': 'font',
            'width_bytes': width_bytes, 'height': height, 'count': count, 'sets': sets}


tables = {
    'regions': [
        region('state', 48, 0xADA0, memory(0xADA0, 0xBC34)),
        region('glyphs', 49, 0xC000, memory(0xC000, 0xE000)),
        region('words', 50, 0x0000, DICT4 + DICT6),
    ],
    'groups': [
        {'name': 'state', 'region': 'state', 'page': 48, 'pages': 0, 'pictures': []},
        {'name': 'words', 'region': 'words', 'page': 50, 'pages': 0, 'pictures': []},
        {'name': 'glyphs', 'region': 'glyphs', 'page': 54, 'pages': 5, 'pictures': ['board', 'title', 'text']},
    ],
    'sets': [{'name': 'common', 'first': 0, 'count': 256}],
    # A picture has at most 8192 pixels, so two of the fonts are in two parts.
    'pictures': [
        font('board/1', 0xC0E0, 2, 10, 51, ['common']),
        font('board/2', 0xC0E0 + 51 * 20, 2, 10, 51, ['common']),
        font('title/1', 0xD5E8, 3, 20, 17, ['common']),
        font('title/2', 0xD5E8 + 17 * 60, 3, 20, 16, ['common']),
        font('text/1', 0xD342, 1, 8, 74, ['common']),
    ],
    'data': [{'id': 'texts', 'region': 'glyphs', 'address': '0xC8D8', 'length': 0xD08}],
}

with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    json.dump(tables, f, indent=1)
    f.write('\n')
