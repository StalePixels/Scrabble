"""usage: sheet.py OUT.png COLUMNS RAM.bin...  screens of RAM dumps on one sheet"""
import sys
from PIL import Image
from screen import screen
files, cols = sys.argv[3:], int(sys.argv[2])
sheet = Image.new('RGB', (cols * 260, (len(files) + cols - 1) // cols * 196), (90, 90, 90))
for i, f in enumerate(files):
    sheet.paste(screen(open(f, 'rb').read()), (i % cols * 260, i // cols * 196))
sheet.save(sys.argv[1])
