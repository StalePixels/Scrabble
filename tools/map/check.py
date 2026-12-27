#!/usr/bin/env python3
"""Decodes every item of map.json, from the original file alone, and stops at the
first that is wrong. Writes pictures and texts to build/map/. Then it lists the
bytes of the file that are in no item.
"""
import json
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = open(os.path.join(ROOT, 'original', 'Scrabble De-Luxe.dsk'), 'rb').read()
ITEMS = {i['id']: i for i in json.load(open(os.path.join(HERE, 'map.json')))}


def fail(name, text):
    sys.exit('%s: %s' % (name, text))


def read(name):
    out = b''
    for p in ITEMS[name]['pieces']:
        if p['offset'] < 0 or p['offset'] + p['length'] > len(FILE):
            fail(name, 'outside the file')
        out += FILE[p['offset']:p['offset'] + p['length']]
    return out


def base(name):
    return int(ITEMS[name]['address'], 16)


def word(b, at):
    return b[at] | b[at + 1] << 8


def glyphs(name):
    i, b = ITEMS[name], read(name)
    w, h, n = i['width'], i['height'], i['count']
    row, first = (w + 7) // 8, w % 8 or 8
    if (b[4], b[5], b[6], b[7]) != (n, row * h, w, h) or len(b) != 8 + n * row * h:
        fail(name, 'its head has other sizes')
    image = Image.new('1', (16 * (w + 2), (n + 15) // 16 * (h + 2)))
    for g in range(n):
        for y in range(h):
            r = b[8 + (g * h + y) * row:][:row]
            bits = [r[0] >> (7 - x) & 1 for x in range(first)] + [r[1 + x // 8] >> (7 - x % 8) & 1 for x in range(w - first)]
            for x, bit in enumerate(bits):
                image.putpixel((g % 16 * (w + 2) + x, g // 16 * (h + 2) + y), bit)
    image.save(os.path.join(OUT, name.replace('/', '-') + '.png'))


def screen(name):
    b = read(name)
    if len(b) != 6912:
        fail(name, 'is not 6912 bytes')
    image = Image.new('1', (256, 192))
    for y in range(192):
        for x in range(256):
            image.putpixel((x, y), b[((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2) + x // 8] >> (7 - x % 8) & 1)
    image.save(os.path.join(OUT, 'loading-screen.png'))


def pointers(name, count):
    b, at = read(name), base(name)
    out = [word(b, 6 + 2 * k) - at for k in range(count)]
    for k, p in enumerate(out):
        if not 6 + 2 * count <= p < len(b):
            fail(name, 'pointer %d leads outside' % (k + 1))
    return b, out


def messages(name):
    b, at = pointers(name, ITEMS[name]['count'])
    end = 0
    with open(os.path.join(OUT, 'messages.txt'), 'w') as f:
        for k, p in enumerate(at):
            if p + 1 + b[p] > len(b):
                fail(name, 'message %d is too long' % (k + 1))
            end = max(end, p + 1 + b[p])
            f.write('%02x %r\n' % (k + 1, ''.join(chr(c & 127) for c in b[p + 1:p + 1 + b[p]])))
    if end != len(b):
        fail(name, 'the last message ends %d bytes before the end' % (len(b) - end))


def counted(name):
    """The items of a list with no count of its own: its first pointer leads to
    the byte after the pointers. An item is a length and that many bytes."""
    b = read(name)
    b, at = pointers(name, (word(b, 6) - base(name) - 6) // 2)
    out, end = [], 0
    for p in at:
        if not b[p] or p + 1 + b[p] > len(b):
            fail(name, 'the item at %d is wrong' % p)
        out.append(b[p + 1:p + 1 + b[p]])
        end = max(end, p + 1 + b[p])
    if end != len(b):
        fail(name, 'ends %d bytes early' % (len(b) - end))
    print(name, len(out))
    return out


def words(texts, sets):
    """Every word, by the rules of docs/map.md."""
    index = read('state/index')
    banks = {4: read('words/a-o'), 6: read('words/p-z')}
    seen, common, records = set(), set(), 0
    for k in range(26):
        bank = banks[4 if k < 15 else 6]
        at, stem, rare = word(index, 2 * k) - 0xC000, '', False
        limit = word(index, 2 * k + 2) - 0xC000 if k not in (14, 25) else None
        while at != limit:
            head = bank[at]
            if not head:
                at += 1
                if at == limit or not bank[at]:
                    break                               # the end of this letter
                rare, head = True, bank[at]
            keep, new = head >> 4 & 7, (head & 15) >> 1
            ends = None
            at += 1
            if head & 1:
                ends = sets[bank[at] - 1]
                at += 1
            stem = stem[:keep] + bank[at:at + new].decode('ascii')
            at += new
            records += 1
            if len(stem) != keep + new or not stem.isalpha() or stem[0] != chr(65 + k):
                fail('words', 'a bad word %r under %s' % (stem, chr(65 + k)))
            made = [stem + texts[e - 1] for e in ends] if ends else []
            if not head & 0x80:
                made.append(stem)
            seen.update(made)
            if not rare:
                common.update(made)
        if limit is not None and not 0 <= limit - at <= 1:
            fail('words', '%s ends at %04x and the next letter starts at %04x' % (chr(65 + k), at, limit))
        if limit is None:
            print('after %s: %d bytes of its bank' % (chr(65 + k), len(bank) - at))
    with open(os.path.join(OUT, 'words.txt'), 'w') as f:
        f.write('\n'.join(sorted(seen)) + '\n')
    print(records, 'records,', len(seen), 'words,', len(common), 'without the rare ones')


def objects():
    b = read('objects/list')
    if b[0] != 0x0F or b[4] != 0x0D or b[5] != 4:
        fail('objects/list', 'its head is wrong')
    known = {base(n) for n in ITEMS if n.split('/')[0] in ('objects', 'board', 'text', 'title', 'endings')}
    for k in range(b[4]):
        kind, number, where = b[6 + 4 * k], b[7 + 4 * k], word(b, 8 + 4 * k)
        if where not in known:
            fail('objects/list', 'object %02x/%02x at %04x is not an item' % (kind, number, where))


def main():
    os.makedirs(OUT, exist_ok=True)
    used = bytearray(len(FILE))
    for name in ITEMS:
        read(name)
        for p in ITEMS[name]['pieces']:
            for o in range(p['offset'], p['offset'] + p['length']):
                if used[o]:
                    fail(name, 'byte %d is in another item too' % o)
                used[o] = 1
    objects()
    for name, i in ITEMS.items():
        if i['kind'] == 'glyphs':
            glyphs(name)
    screen('loading/screen')
    messages('objects/messages')
    pointers('objects/buffers', 16)
    words([t.decode('ascii') for t in counted('endings/list')], counted('endings/sets'))
    print(len(ITEMS), 'items decoded')
    start = None
    for o in range(len(FILE) + 1):
        free = o < len(FILE) and not used[o]
        if free and start is None:
            start = o
        elif not free and start is not None:
            print('in no item: %d to %d (%d bytes, first %s)' % (start, o - 1, o - start, FILE[start:start + 6].hex(' ')))
            start = None


main()
