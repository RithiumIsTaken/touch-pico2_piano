#!/usr/bin/env python3
"""Turn the dump from host_render into a PNG contact sheet.  usage: host_render.py dump.txt out.png"""
import sys
from PIL import Image, ImageDraw

lines = open(sys.argv[1]).read().split('\n')
screens, i = [], 0
while i + 64 < len(lines):
    label = lines[i]; rows = lines[i+1:i+65]
    if len(rows[0]) != 128: break
    screens.append((label, rows)); i += 65

S, PAD, COLS = 3, 10, 3
rowsn = (len(screens) + COLS - 1) // COLS
W = COLS * (128*S + PAD) + PAD
H = rowsn * (64*S + PAD + 14) + PAD
img = Image.new('RGB', (W, H), (30, 30, 30))
d = ImageDraw.Draw(img)
for n, (label, rows) in enumerate(screens):
    ox = PAD + (n % COLS) * (128*S + PAD)
    oy = PAD + (n // COLS) * (64*S + PAD + 14)
    d.text((ox, oy), label, fill=(200, 200, 200))
    oy += 14
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c == '#':
                d.rectangle([ox+x*S, oy+y*S, ox+x*S+S-1, oy+y*S+S-1], fill=(120, 200, 255))
            else:
                d.rectangle([ox+x*S, oy+y*S, ox+x*S+S-1, oy+y*S+S-1], fill=(5, 10, 20))
img.save(sys.argv[2])
print(len(screens), 'screens ->', sys.argv[2])
