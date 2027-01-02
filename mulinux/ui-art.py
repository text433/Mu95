#!/usr/bin/env python3
"""Turn the dragon interface pictures (MU-Zvinas/PNG) into game files.

    ui_art.py <MU-Zvinas/PNG> <Mu-Linux client folder> <output>

Output: <output>/game/Content/ui/.../name-ui.ozj|ozt, which ui.patch makes the
client load in place of name.ozj, and <output>/touch/*.png for the phone
controls. The pictures have a black background instead of transparency, so
transparency is made here. Needs Pillow, numpy and scipy.
"""
import io
import os
import sys

import numpy as np
from PIL import Image
from scipy import ndimage

# Mostly transparent glass with thin lines: the picture is nearly all black, so
# the transparency of the original drawing is kept.
GLASS = {'joy-base', 'joy-active', 'ring'}
# Full rectangles whose black is part of the picture.
SOLID = {'button', 'hud-ag', 'loot'}
TOUCH_WIDTH = {'hud-hp': 240, 'hud-mp': 240, 'hud-ag': 560, 'button': 366, 'loot': 192, 'joy-knob': 372}
# How wide a black gap still belongs to the drawing (part of the picture height).
GAP = {'Cursor': .02, 'Cursorget': .02, 'Cursorpush': .02, 'Cursortalk': .015, 'Nis_rsframe': .01, 'hud-hp': .01, 'hud-mp': .01}
# Two pictures with one name; these are the ones that were not redrawn.
OTHER = {'Guild.ozt', 'Nis_rsframe.ozj'}
DARK = 20       # brightest channel that still counts as background


def read_original(path):
    """The game's own picture: OZJ is a JPEG after 24 bytes, OZT a TGA after 4."""
    with open(path, 'rb') as f:
        data = f.read()
    skip = {'ozj': 24, 'ozt': 4}.get(path.rsplit('.', 1)[1].lower(), 0)
    return Image.open(io.BytesIO(data[skip:]), formats=['JPEG', 'TGA', 'PNG'])


def clean_edges(picture, n=6):
    """The pictures were cut from a gray sheet and keep a line of it at the edge."""
    rgb = np.asarray(picture).copy()
    rgb[:n], rgb[-n:] = rgb[n], rgb[-n - 1]
    rgb[:, :n], rgb[:, -n:] = rgb[:, n:n + 1], rgb[:, -n - 1:-n]
    return Image.fromarray(rgb)


def cut_out(picture, original, stem):
    """Transparency for a picture on black. Black gaps inside the drawing, such
    as those between scales, stay black; open black around it becomes clear."""
    width, height = picture.size
    bright = np.asarray(picture).max(2)
    drawn = ndimage.binary_opening(bright >= DARK, iterations=1)
    r = GAP.get(stem, 0.03) * min(width, height)
    pad = int(r) + 2
    wide = np.pad(drawn, pad, mode='edge')
    # Closing with a disc: grow by r, then shrink by r.
    grown = ndimage.distance_transform_edt(~wide) <= r
    closed = (ndimage.distance_transform_edt(grown) > r)[pad:-pad, pad:-pad] | drawn
    old = np.asarray(original.getchannel('A').resize(picture.size, Image.BILINEAR))
    labels, _ = ndimage.label(~closed)
    size = np.bincount(labels.ravel())
    hits = np.bincount(labels.ravel(), weights=(old < 24).ravel())
    back = hits > 0.1 * size
    back[0] = False
    alpha = np.where(back[labels], 0, 255).astype(np.uint8)
    if stem == 'hud-main':
        # The plate in the middle is as dark as the background; it kept its shape.
        x0, x1 = int(width * .24), int(width * .76)
        alpha[:, x0:x1] = np.maximum(alpha, old)[:, x0:x1]
    # A soft edge of about one pixel in the game.
    soft = width / original.width / 2
    return Image.fromarray(ndimage.gaussian_filter(alpha.astype(np.float32), soft).round().astype(np.uint8))


def shrink(picture, alpha, size, glass=False):
    if alpha is None:
        return picture.resize(size, Image.LANCZOS)
    a = np.asarray(alpha.resize(size, Image.BOX if size[0] <= alpha.width else Image.BILINEAR)).astype(np.float32)
    rgb = np.asarray(picture.resize(size, Image.BOX if size[0] <= picture.width else Image.BICUBIC)).astype(np.float32)
    if glass:   # on black the colour is already dimmed by the transparency
        rgb = np.where(a[..., None] > 7, np.minimum(255, rgb * 255 / np.maximum(a, 1)[..., None]), rgb)
    return Image.fromarray(np.dstack([rgb, a]).round().astype(np.uint8), 'RGBA')


def save_game(image, path):
    if path.lower().endswith('.ozj'):
        out = io.BytesIO()
        image.convert('RGB').save(out, 'JPEG', quality=93, subsampling=0)
        data = out.getvalue()[:24] + out.getvalue()
    else:
        # The client reads only uncompressed TGA, rows from the bottom up.
        head = bytes([0, 0, 2] + [0] * 9) + image.width.to_bytes(2, 'little') + image.height.to_bytes(2, 'little') + bytes([32, 8])
        data = head[:4] + head + image.convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM).tobytes('raw', 'BGRA')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)


def main():
    art, client, out = sys.argv[1:4]
    originals = {}
    for folder in ('bin/Client/Content/ui/interface', 'bin/Client/Content/ui/login',
                   'bin/Client/Content/ui/loading', 'src/platform/Web/touch'):
        for name in os.listdir(os.path.join(client, folder)):
            stem = name.rsplit('.', 1)[0]
            if not stem.lower().endswith('-hd') and name not in OTHER:
                originals[stem] = folder + '/' + name

    files = sorted(os.listdir(art))
    for file in files:
        stem = file[:-4]
        picture = Image.open(os.path.join(art, file)).convert('RGB')
        path = originals[stem]
        original = read_original(os.path.join(client, path))
        width, height = original.size
        alpha = None
        if original.mode == 'RGBA':
            if stem in GLASS or stem in SOLID:
                alpha = original.getchannel('A').resize(picture.size, Image.BICUBIC)
            else:
                picture = clean_edges(picture)
                alpha = cut_out(picture, original, stem)
        if path.startswith('src/'):
            size = picture.size
            if stem in TOUCH_WIDTH:
                size = (TOUCH_WIDTH[stem], round(TOUCH_WIDTH[stem] * height / width))
            os.makedirs(out + '/touch', exist_ok=True)
            shrink(picture, alpha, size, stem in GLASS).save(out + '/touch/' + file)
        else:
            # The client takes whole multiples only. Three times the 640x480
            # interface is enough for a 1440 line screen.
            k = 3 if picture.width >= 3 * width else 2
            name = path[len('bin/Client/'):].rsplit('.', 1)
            save_game(shrink(picture, alpha, (width * k, height * k)), '%s/game/%s-ui.%s' % (out, *name))
    print('%d pictures' % len(files))


if __name__ == '__main__':
    main()
