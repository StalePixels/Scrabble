"""Memory as the original has it after loading.

MEM is the 64K that the CPU sees with bank 0 at 0xC000. BANK4 and BANK6 are the
dictionaries. SRC has the file offset of each byte of MEM, or -1.
"""
import os

from disk import FILES, RAW, ROOT, data

OUT = os.path.join(ROOT, 'build', 'map')
MEM = bytearray(65536)
SRC = [-1] * 65536


def body(name):
    """The offsets of a file after its +3DOS header, with the header's length."""
    offsets = FILES[name]
    head = data(offsets[:128])
    return offsets[128:128 + (head[16] | head[17] << 8)]


def load(name, address):
    for i, o in enumerate(body(name)):
        MEM[address + i], SRC[address + i] = RAW[o], o


load('CODE3.BIN', 0xC000)
load('CODE1.BIN', 0x639C)
load('CODE2.BIN', 0x89D0)
DICT4, DICT6 = body('DICT1.BIN'), body('DICT2.BIN')
BANK4, BANK6 = data(DICT4), data(DICT6)
