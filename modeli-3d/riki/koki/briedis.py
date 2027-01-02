"""briedis.py <Content> <out Content>: the deer heads on the walls of Devias (Object03): antlers with furrows and knots, a mane on the neck, eyes of glass.

The head was cut from one blurred picture; the antlers were four-sided.  Every point keeps its place in the picture, so the colours are the old ones.
"""
import copy, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles, muskuli, kazoks
from ozols import find
PLACE = os.path.join('map', '02-Devias', 'objects'); unit = detail.unit


def eyes(q, B, im, at, r):
    """A ball in each eye of the picture: dark, with a light point."""
    H, W = im.shape[:2]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); dark = np.argmin(im[:H // 4, :W // 3].sum(-1)); dark = ((dark % (W // 3) + .5) / W, (dark // (W // 3) + .5) / H); hits = []
    for f in q.f:
        t = np.array([q.t[i][:2] for i in f[2]]); M = np.c_[t[1] - t[0], t[2] - t[0]]
        if abs(np.linalg.det(M)) < 1e-9: continue
        w = np.linalg.solve(M, np.array(at) - t[0]); w = np.r_[1 - w.sum(), w]
        if w.min() > -.02: p = P[list(f[0])]; hits.append((w @ p, unit(np.cross(p[1] - p[0], p[2] - p[0])), q.v[f[0][0]][0]))
    for c, n, bone in hits:
        R, o = B[bone][:3, :3], B[bone][:3, 3]; base = (len(q.v), len(q.n), len(q.t)); x = unit(np.cross(n, (0, 0, 1))); y = np.cross(n, x); rows, cols = 5, 12
        for i in range(rows + 1):
            for j in range(cols + 1):
                a, b = i / rows * 1.9, j / cols * 2 * np.pi; d = n * np.cos(a) + (x * np.cos(b) + y * np.sin(b)) * np.sin(a); q.v.append((bone, 0, *(R.T @ (c - n * r * .35 + d * r - o)))); q.n.append((bone, 0, *(R.T @ d), 0, 0)); q.t.append((dark[0], dark[1]))
        for i in range(rows):
            for j in range(cols): a = i * (cols + 1) + j; b = a + cols + 1; q.f += [tuple(tuple(k + s for k in g) for s in base) + (b'',) for g in ((a, b, b + 1), (a, b + 1, a + 1))]
    return len(hits)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); src = os.path.join(content, PLACE); m = bmd.load(find(src, 'Object03.bmd')); q = m.meshes[0]; q.f = [f for f in q.f if max(abs(q.t[t][0]) for t in f[2]) < 2]      # a stray sheet inside the head
    pic = mufiles.read(find(src, 'deer.OZJ')).convert('RGB'); im = np.asarray(pic, float); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]
    print('faces', len(q.f)); muskuli.swell(q, B, muskuli.relief(pic, .6, 5, 1.1), {None: .8}, 7.0, 2, sharp=-.3); print('swollen', len(q.f)); print('eyes', eyes(q, B, im, (.178, .093), 2.6))
    antler = ((.40, 0, 1, 1), (0, .56, 1, 1), (0, 0, .50, .20), (0, 0, .17, .50))
    print('locks', kazoks.locks(q, B, im, lambda c: c.max(-1) > 0, antler, (), 17., 3.4, 5.2, .30, .5, (0, .05, -1.)))
    bmd.save(m, os.path.join(folder, 'Object03.bmd')); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
