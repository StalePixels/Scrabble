"""usage: screen.py RAM.bin OUT.png [BANK]  a Spectrum screen of a RAM dump as a PNG"""
import sys
from PIL import Image


def screen(ram, bank=5):
    s = ram[bank * 16384:bank * 16384 + 6912]
    im = Image.new('RGB', (256, 192))
    for y in range(192):
        row = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
        for x in range(256):
            a = s[6144 + (y >> 3) * 32 + (x >> 3)]
            c = a & 7 if s[row + (x >> 3)] >> (7 - (x & 7)) & 1 else a >> 3 & 7
            v = 255 if a & 64 else 205
            im.putpixel((x, y), (v * (c >> 1 & 1), v * (c >> 2), v * (c & 1)))
    return im


if __name__ == '__main__':
    screen(open(sys.argv[1], 'rb').read(), int(sys.argv[3]) if len(sys.argv) > 3 else 5).save(sys.argv[2])
