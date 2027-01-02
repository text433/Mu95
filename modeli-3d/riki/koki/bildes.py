#!/usr/bin/env python3
"""The own*.ozj/.ozt pictures of item models in two sizes: bildes.py <item folder...>.

own<name>.ozj     a small one, 8 (or 4) times smaller: fetched with the model before the login screen
own<name>-ui.ozj  the sharp one: the game puts it in its place while it runs (Texture.cpp, UploadHD)
Swords (long, narrow pictures) get at most 2^16 dots, the rest 2^18: more can't be seen and costs the phone memory.
"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__)); sys.path[1:1] = [os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image
import mufiles


def resize(im, size):
    if im.size == size: return im
    if im.mode != 'RGBA': return im.resize(size, Image.LANCZOS)
    return im.convert('RGBa').resize(size, Image.BOX).convert('RGBA')     # clear dots lend no color


for folder in sys.argv[1:]:
    for name in sorted(os.listdir(folder)):
        stem, ext = os.path.splitext(name); path = os.path.join(folder, name)
        if not stem.startswith('own') or stem.endswith('-ui') or os.path.exists(os.path.join(folder, stem + '-ui' + ext)): continue
        im = mufiles.read(path); w, h = im.size; most = 2 ** 16 if max(w, h) >= 4 * min(w, h) else 2 ** 18
        while w * h > most: w, h = w // 2, h // 2
        k = next((k for k in (8, 4, 2) if min(w, h) // k >= 16 and w % k == h % k == 0), 0)
        if not k: continue
        mufiles.write(resize(im, (w, h)), os.path.join(folder, stem + '-ui' + ext)); mufiles.write(resize(im, (w // k, h // k)), path); print(name, im.size, (w, h), (w // k, h // k))
