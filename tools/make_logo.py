#!/usr/bin/env python3
"""Turn the Sigma 4PC logo (a flat image with a white background) into:
   - assets/sigma.ico      transparent icon, 16..256 px
   - assets/logo160.dat   160x160 BGRA, white background, for GDI StretchDIBits
   - assets/logo-256.png  preview

Usage: python3 tools/make_logo.py path/to/logo.jpg
"""
import os
import sys
from collections import deque

from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src_path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'assets', 'logo-source.jpg')

src = Image.open(src_path).convert('RGB')
big = src.resize((src.width * 4, src.height * 4), Image.LANCZOS)
w, h = big.size
px = big.load()


def is_bg(p):
    r, g, b = p
    mx, mn = max(r, g, b), min(r, g, b)
    lum = (r * 299 + g * 587 + b * 114) // 1000
    return (mx - mn) < 18 and lum > 138


# flood fill from the border: removes the white background and the soft drop shadow
bg = bytearray(w * h)
q = deque()
for x in range(w):
    for y in (0, h - 1):
        i = y * w + x
        if not bg[i] and is_bg(px[x, y]):
            bg[i] = 1
            q.append((x, y))
for y in range(h):
    for x in (0, w - 1):
        i = y * w + x
        if not bg[i] and is_bg(px[x, y]):
            bg[i] = 1
            q.append((x, y))
while q:
    x, y = q.popleft()
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        nx, ny = x + dx, y + dy
        if 0 <= nx < w and 0 <= ny < h:
            i = ny * w + nx
            if not bg[i] and is_bg(px[nx, ny]):
                bg[i] = 1
                q.append((nx, ny))

mask = Image.new('L', (w, h), 255)
mp = mask.load()
for y in range(h):
    row = y * w
    for x in range(w):
        if bg[row + x]:
            mp[x, y] = 0
mask = mask.filter(ImageFilter.GaussianBlur(1.1))

bbox = mask.getbbox()
logo = big.crop(bbox)
alpha = mask.crop(bbox)

side = max(logo.width, logo.height)
margin = int(side * 0.06)
side += margin * 2
canvas = Image.new('RGB', (side, side), (255, 255, 255))
acanvas = Image.new('L', (side, side), 0)
ox = (side - logo.width) // 2
oy = (side - logo.height) // 2
canvas.paste(logo, (ox, oy))
acanvas.paste(alpha, (ox, oy))
canvas.putalpha(acanvas)

master = canvas.resize((1024, 1024), Image.LANCZOS)
sizes = [256, 128, 64, 48, 40, 32, 24, 20, 16]
imgs = [master.resize((s, s), Image.LANCZOS) for s in sizes]
imgs[0].save(os.path.join(ROOT, 'assets', 'sigma.ico'), format='ICO',
             sizes=[(s, s) for s in sizes], append_images=imgs[1:])
master.resize((256, 256), Image.LANCZOS).save(os.path.join(ROOT, 'assets', 'logo-256.png'))

LW = 160
flat = Image.new('RGB', (LW, LW), (255, 255, 255))
flat.paste(master.resize((LW, LW), Image.LANCZOS), (0, 0), master.resize((LW, LW), Image.LANCZOS))
out = bytearray()
data = flat.tobytes()
for i in range(0, len(data), 3):
    out += bytes((data[i + 2], data[i + 1], data[i], 0))
with open(os.path.join(ROOT, 'assets', 'logo160.dat'), 'wb') as f:
    f.write(bytes(out))
print('wrote assets/sigma.ico, assets/logo160.dat and assets/logo-256.png')
