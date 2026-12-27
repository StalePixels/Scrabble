"""usage: glyphs.py OUT.png   the three sets of glyphs of the original on one sheet"""
import sys
from PIL import Image, ImageDraw
from orig import MEM

SETS = {'board': (0xC0D8, 102, 10, 10), 'text': (0xD33A, 74, 6, 8), 'title': (0xD5E0, 33, 20, 20)}


def glyph(name, n):
    """Rows of 0 and 1 of glyph n, which counts from 1. The first byte of a row has
    the pixels that are more than whole bytes, in its high bits."""
    at, count, width, height = SETS[name]
    row = (width + 7) // 8
    at += 8 + (n - 1) * row * height
    first = width % 8 or 8
    return [[MEM[at + y * row + x // 8] >> (7 - x % 8) & 1 for x in range(row * 8)
             if not first <= x < 8] for y in range(height)]


if __name__ == '__main__':
    sheet = Image.new('RGB', (1000, 1040), (40, 40, 90))
    draw, y = ImageDraw.Draw(sheet), 0
    for name, (_, count, width, height) in SETS.items():
        cols, cw, ch = 17, 56, max(height * 3, 24) + 12
        for n in range(1, count + 1):
            px, py = (n - 1) % cols * cw, y + (n - 1) // cols * ch
            draw.text((px, py), '%02x' % n, (255, 255, 0))
            for r, row in enumerate(glyph(name, n)):
                for c, bit in enumerate(row[:width]):
                    s = 2 if name == 'title' else 3
                    draw.rectangle((px + 14 + c * s, py + r * s, px + 13 + c * s + s, py + r * s + s - 1), (255,) * 3 if bit else (0,) * 3)
        y += (count + cols - 1) // cols * ch + 8
    sheet.save(sys.argv[1])
