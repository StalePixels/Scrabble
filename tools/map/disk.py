"""Sectors and files of the original disk image, with the place of every byte.

Data(...) values are lists of file offsets, so a byte never loses its origin.
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
IMAGE = os.path.join(ROOT, 'original', 'Scrabble De-Luxe.dsk')
RAW = open(IMAGE, 'rb').read()


def tracks():
    """{track: {sector id: (offset, size)}}"""
    out, at = {}, 256
    for t in range(RAW[48] * RAW[49]):
        size = RAW[52 + t] * 256
        if not size:
            continue
        head, pos, out[t] = RAW[at:at + 256], at + 256, {}
        for i in range(head[21]):
            info = head[24 + 8 * i:32 + 8 * i]
            length = info[6] + 256 * info[7]
            out[t][info[2]] = (pos, length)
            pos += length
        at += size
    return out


TRACKS = tracks()


def sector(track, number):
    pos, length = TRACKS[track][number]
    return list(range(pos, pos + length))


def data(offsets):
    return bytes(RAW[o] for o in offsets)


def files():
    """{name: offsets} from the +3DOS directory: 1K blocks from track 1."""
    def block(n):
        out = []
        for k in range(2 * n, 2 * n + 2):
            out += sector(1 + k // 9, k % 9 + 1)
        return out

    directory, out = data(block(0) + block(1)), {}
    for i in range(0, 2048, 32):
        entry = directory[i:i + 32]
        if entry[0] == 0xE5:
            continue
        name = bytes(c & 127 for c in entry[1:12]).decode()
        name = (name[:8].rstrip() + '.' + name[8:]).rstrip('. ')
        records = entry[15]
        run = [o for b in entry[16:] if b for o in block(b)]
        out[name] = out.get(name, []) + run[:records * 128]
    return out


FILES = files()
