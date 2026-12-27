#!/usr/bin/env python3
"""Paints every picture of the game and writes the palettes and the masks.

It reads the shapes from original/ and has none itself: each rule says what a
set or a clear bit is, and gives that thing a colour. Then it writes
art/*.png, and a sheet of all of them in build/art/.
"""
import os
import subprocess
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(ROOT, 'tools', 'map'), os.path.join(ROOT, 'tools')]
from disk import FILES, data                                    # noqa: E402
from glyphs import SETS, glyph                                  # noqa: E402

CLEAR = 227
LEVEL = [0, 36, 73, 109, 146, 182, 219, 255]


class Palette:
    """Colours of three levels, 0 to 7, by index. A new one gets the next index."""
    def __init__(self, fixed, first):
        self.colours, self.next = dict(fixed), first
        self.index = {}

    def __call__(self, *rgb):
        if rgb not in self.index:
            if self.next == CLEAR:
                self.next += 1
            self.index[rgb] = self.next
            self.colours[self.next] = rgb
            self.next += 1
        return self.index[rgb]

    def bytes(self):
        out = [0] * 768
        for i, c in self.colours.items():
            out[3 * i:3 * i + 3] = [LEVEL[n] for n in c]
        out[3 * CLEAR:3 * CLEAR + 3] = [255, 0, 219]
        return out


# Indexes 1 and 8 to 15 are those of src/screen/colours.h.
PAPER_RGB = (0, 1, 2)
INKS = [(7, 7, 7), (7, 7, 6), (7, 7, 5), (7, 6, 4), (7, 6, 3), (7, 5, 3), (6, 5, 2), (6, 4, 2)]
PAPER = 1
pal = Palette({0: (0, 0, 0), PAPER: PAPER_RGB, **{8 + i: c for i, c in enumerate(INKS)}}, 16)

FACE = [(7, 7, 7), (7, 7, 6), (7, 7, 5), (7, 6, 4), (6, 5, 3)]          # ivory, from the light down
WALNUT = [(5, 3, 1), (4, 2, 1), (4, 2, 0), (3, 1, 0), (2, 1, 0)]
WOOD = [(6, 4, 2), (5, 3, 1), (4, 2, 1), (3, 2, 1), (2, 1, 0)]
INK_BROWN, SHADOW, GRID = (2, 1, 0), (0, 1, 1), (0, 2, 1)
GOLD = [(7, 7, 4), (7, 6, 1), (7, 5, 0), (6, 4, 0), (4, 2, 0)]
# A set bit and a clear bit of a square: plain, then the premiums, then the centre.
SQUARES = {2: ((1, 4, 2), (1, 3, 2)), 3: ((3, 5, 7), (2, 4, 6)), 4: ((2, 3, 7), (1, 2, 5)),
           5: ((7, 5, 6), (6, 3, 4)), 6: ((7, 2, 1), (5, 0, 0)), 7: ((7, 6, 3), (6, 3, 4))}


def step(ramp, y, height):
    return ramp[y * len(ramp) // height]


def outside(rows):
    """The clear bits that touch the edge of a glyph."""
    h, w = len(rows), len(rows[0])
    todo = [(x, y) for y in range(h) for x in range(w) if (x in (0, w - 1) or y in (0, h - 1)) and not rows[y][x]]
    seen = set(todo)
    while todo:
        x, y = todo.pop()
        for p in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= p[0] < w and 0 <= p[1] < h and p not in seen and not rows[p[1]][p[0]]:
                seen.add(p)
                todo.append(p)
    return seen


def wood(rows, height):
    return [[pal(*(step(WOOD[:3], y, height) if b else WOOD[4])) for b in row] for y, row in enumerate(rows)]


def tile(rows, face, ink, dark, corner):
    """A tile with the light from the top left. `dark`: its set bits are the ink."""
    h, w = len(rows), len(rows[0])
    out = []
    for y in range(h):
        line = []
        for x in range(w):
            edge = x in (0, w - 1) or y in (0, h - 1)
            bit = rows[y][x] ^ dark
            if x in (0, w - 1) and y in (0, h - 1):
                line.append(corner)
            elif edge:
                line.append(pal(*(face[0] if x == 0 or y == 0 else face[4])))
            else:
                line.append(pal(*(step(face[1:4], y, h) if bit else ink)))
        out.append(line)
    return out


def paint_board(n, rows):
    if n == 1:
        return [[PAPER] * 10 for _ in rows]
    if n in SQUARES:
        light, dark = SQUARES[n]
        return [[pal(*(GRID if n != 7 and (x == 0 or y == 0) else light if b else dark)) for x, b in enumerate(row)]
                for y, row in enumerate(rows)]
    if n in (8, 9, 0x10, 0x11):         # the cursor: the clear bits are the thing
        core = {(x, y) for y in range(1, 9) for x in range(1, 9) if not rows[y][x]}
        near = {(x + i, y + j) for x, y in core for i, j in ((0, 1), (1, 0), (0, -1), (-1, 0))}
        return [[pal(*step(GOLD, y, 10)) if (x, y) in core else pal(1, 0, 0) if (x, y) in near else CLEAR
                 for x in range(10)] for y in range(10)]
    if n in (0x32, 0x34) or 0x3D <= n <= 0x40 or 0x0A <= n <= 0x0F or 0x60 <= n <= 0x65:
        return wood(rows, 10)
    if 0x45 <= n <= 0x5F:
        return tile(rows, WALNUT, (7, 7, 5), 1, pal(*SHADOW))
    if n == 0x66:
        return [[pal(2, 5, 3)] * 10 for _ in rows]
    return tile(rows, FACE, INK_BROWN, 0, pal(*SHADOW))


def paint_title(n, rows):
    if n == 1:
        return [[PAPER] * 20 for _ in rows]
    if n >= 0x1D:
        return wood(rows, 20)
    out, back = [], outside(rows)
    for y, row in enumerate(rows):
        line = []
        for x, b in enumerate(row):
            if (x, y) in back:
                line.append(PAPER)
            elif not b:
                line.append(pal(*INK_BROWN))
            elif x <= 1 or y <= 1:
                line.append(pal(*FACE[0]))
            elif x >= 18 or y >= 18:
                line.append(pal(*FACE[4]))
            else:
                line.append(pal(*step(FACE[1:4], y, 20)))
        out.append(line)
    return out


def paint_text(n, rows):
    if n == 8:                          # the cursor
        return [[pal(*step(GOLD, y, 8))] * 6 for y in range(8)]
    return [[8 + y if b else PAPER for b in row] for y, row in enumerate(rows)]


def save(name, image, palette):
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    image.putpalette(palette.bytes())
    image.save(path)


def font(name, kind, painter, parts, sheet):
    _, count, width, height = SETS[kind]
    row, first, done = (width + 7) // 8 * 8, width % 8 or 8, 0
    for part, size in enumerate(parts, 1):
        image = Image.new('P', (row, size * height), PAPER)
        for i in range(size):
            n = done + i + 1
            pixels = painter(n, glyph(kind, n))
            for y, line in enumerate(pixels):
                for x, c in enumerate(line):
                    image.putpixel((x if x < first else x + 8 - first, i * height + y), c)
            sheet.append((kind, n, pixels))
        done += size
        save('%s/%d' % (name, part), image, pal)
    assert done == count


# --- the loading screen ---
def loading():
    s = data(FILES['SCRAB.BIN'][128:128 + 6912])
    p = Palette({0: (0, 0, 0)}, 1)
    reds = [(5, 0, 0), (6, 0, 0), (6, 1, 0), (7, 1, 0), (6, 1, 0), (6, 0, 0), (5, 0, 0), (4, 0, 0)]
    inks = {6: [(7, 7, 4), (7, 7, 1), (7, 6, 0), (7, 5, 0)], 7: [(7, 7, 7), (7, 7, 6), (7, 6, 5), (6, 6, 5)],
            4: [(4, 7, 3), (2, 6, 2), (1, 5, 1), (1, 5, 1)]}
    image = Image.new('P', (256, 192))
    for y in range(192):
        at = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
        for x in range(256):
            bit, a = s[at + (x >> 3)] >> (7 - (x & 7)) & 1, s[6144 + (y >> 3) * 32 + (x >> 3)]
            c = a & 7 if bit else a >> 3 & 7
            if c == 2:
                rgb = reds[y // 24]
            elif c in inks:
                rgb = inks[c][(y & 7) // 2] if not 104 <= y < 136 else inks[c][(y - 104) // 8]
            else:
                rgb = (0, 0, 0)
            image.putpixel((x, y), p(*rgb) if rgb != (0, 0, 0) else 0)
    save('loading/screen', image, p)


def draw_sheet(items):
    sizes = {'board': (10, 17), 'title': (20, 17), 'text': (6, 25)}
    image, y, kind, i = Image.new('P', (17 * 22, 330), 0), 0, None, 0
    for k, n, pixels in items:
        w, cols = sizes[k]
        if k != kind:
            y += 0 if kind is None else (i + sizes[kind][1] - 1) // sizes[kind][1] * (len(last) + 2) + 6
            kind, i = k, 0
        for r, line in enumerate(pixels):
            for c, v in enumerate(line):
                image.putpixel((i % cols * (w + 2) + c, y + i // cols * (len(pixels) + 2) + r), v)
        last, i = pixels, i + 1
    image.putpalette(pal.bytes())
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    image.convert('RGB').resize((image.width * 3, image.height * 3), Image.NEAREST).save(os.path.join(ROOT, 'build', 'art', 'sheet.png'))


if __name__ == '__main__':
    items = []
    font('board', 'board', paint_board, (51, 51), items)
    font('title', 'title', paint_title, (17, 16), items)
    font('text', 'text', paint_text, (74,), items)
    # The fonts that came first have a palette without the later colours.
    for name in ('board/1', 'board/2', 'title/1', 'title/2', 'text/1'):
        path = os.path.join(ROOT, 'art', name + '.png')
        image = Image.open(path)
        image.load()
        save(name, image, pal)
    loading()
    draw_sheet(items)
    masks = os.path.join(ROOT, 'tools', 'masks.py')
    for args in (['palette', 'common', 'art/board/1.png'], ['palette', 'loading', 'art/loading/screen.png'], ['make'], ['check']):
        subprocess.run([sys.executable, masks] + args, cwd=ROOT, check=True)
