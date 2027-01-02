#!/usr/bin/env python3
"""The wings of light: Wings of Elf and Wings of Spirits.  Their picture is a small soft glow on black.  The veins in it are found as the ridges of the glow and
drawn again as thin lines on a picture eight times finer, with a fine net between them; the colours and the brightness stay.

  python3 elfasparni.py <original Content> <output Content> [000 003]
"""
import os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '..'), os.path.join(HERE, '..', 'viss')]
from PIL import Image
import bmd, detail, mufiles, kalums
ITEM = os.path.join('item', '12-wings')


def blur(a, s):
    r = int(s * 3 + 1); k = np.exp(-(np.arange(-r, r + 1) / s) ** 2 / 2); k /= k.sum()
    for ax in (0, 1): a = np.apply_along_axis(lambda v: np.convolve(np.pad(v, r, 'edge'), k, 'valid'), ax, a)
    return a


def big(a, size): return np.dstack([np.asarray(Image.fromarray(a[..., c].astype('float32')).resize((size, size), Image.BICUBIC)) for c in range(a.shape[2])]).clip(0)


def ridges(L, s, w):
    """Lines of `w` points along the crests of L at the scale s (Steger): how near the crest is, times how high it stands."""
    L = blur(L, s); gy, gx = np.gradient(L); gyy, gyx = np.gradient(gy); gxy, gxx = np.gradient(gx); m, d = (gxx + gyy) / 2, np.hypot((gxx - gyy) / 2, gxy); e = m - d
    t = .5 * np.arctan2(2 * gxy, gxx - gyy) + np.pi / 2; vx, vy = np.cos(t), np.sin(t); q = gx * vx + gy * vy; off = q / np.minimum(e, -1e-6); return np.exp(-(off / w) ** 2) * np.maximum(-e, 0) * s * s * (e < 0)


def net(size, cell, w, seed=3):
    """A net of thin lines with irregular cells, as in the wing of a dragonfly."""
    n = int(size / cell) + 3; rng = np.random.default_rng(seed); J = rng.uniform(.12, .88, (n, n, 2)); y, x = np.mgrid[:size, :size] / cell + 1; iy, ix = y.astype(int), x.astype(int); D = []
    for j in (-1, 0, 1):
        for i in (-1, 0, 1): a, b = (iy + j).clip(0, n - 1), (ix + i).clip(0, n - 1); D.append(np.hypot(a + J[a, b, 0] - y, b + J[a, b, 1] - x))
    D = np.sort(np.array(D), 0); return np.exp(-((D[1] - D[0]) * cell / w) ** 2)


def light(im, size=512, fine=(2.2, 4.5), line=1.5, soft=.66, gain=.8, cell=15.):
    a = np.asarray(im.convert('RGB'), float); k = size / a.shape[0]; A = big(a, size); L = A.max(2); f = k / 8
    R = sum(ridges(L, s * f * 2, line * f ** .5) * g for s, g in zip(fine, (1., .8))); R = R / np.percentile(R[L > 30], 97); R = R.clip(0, 1.4) ** .8
    hue = blurred = np.dstack([blur(A[..., c], 6 * f) for c in range(3)]); hue = hue / np.maximum(hue.max(2, keepdims=True), 8)
    y, x = np.mgrid[:size, :size] / size * 512; out = A * soft * (.82 + .18 * kalums.noise(x * .25, y * .25)[..., None]) + hue * (R * (L * .75 + 40) * (L > 6))[..., None] * gain
    out += hue * (net(size, cell * size / 512, 1.3) * (1 - R.clip(0, 1)) * (blur(L, 5 * f) - 24).clip(0, 80) * .55)[..., None]; return out * A.sum() / out.sum()


def make(content, out, k):
    src, folder = os.path.join(content, ITEM, k), os.path.join(out, ITEM, k); os.makedirs(folder, exist_ok=True); name = next(f for f in os.listdir(src) if f.lower().endswith('.bmd')); m = bmd.load(os.path.join(src, name)); q = m.meshes[0]; own = 'own' + name[:-4].lower()
    a = light(mufiles.read(os.path.join(src, next(f for f in os.listdir(src) if f.lower() == q.file.lower().replace('.jpg', '.ozj'))))); mufiles.write(Image.fromarray(a.clip(0, 255).round().astype('uint8')), os.path.join(folder, own + '.ozj')); q.file = own + '.jpg'; bmd.save(m, os.path.join(folder, name)); print(k, name, q.file, a.mean((0, 1)).round(1))


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or ('000', '003'): make(content, out, k)
