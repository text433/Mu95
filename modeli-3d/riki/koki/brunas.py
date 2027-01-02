#!/usr/bin/env python3
"""Armour with real depth: brunas.py <original Content> <out> [set/file.bmd ...] (all of TABLE without names).

The plates, straps, rivets and creases that were only painted stand out from the surface (muskuli.swell), read from
the redrawn picture of the piece (teksturas). Pictures stay as they are, so nothing new is loaded but the points.
Relief fades towards open edges, sharp corners and thin places, so that pieces still meet at the waist, the neck and the wrists,
and an edge between two bones is never cut: the piece bends as before. Skin, hair and cloth cut out of a picture stay.
Helmets are left alone: the slit for the eyes is one straight painted line, and relief made it ragged.
Afterwards vieglak.py --far .18 --turn .3 takes out the points that do not show.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from PIL import Image
from zobeni import relief, thick
from muskuli import swell
REDRAWN = os.path.join(here, '..', '..', 'teksturas')
KEEP = ('hide', 'skin', 'level', 'hair')

#   folder: (depth, sharpness of the relief in 1/256 of the picture: fine, broad)
TABLE = {
    '00-Bronze': (1.7, 2.5, 14), '01-Dragon': (1.5, 2., 12), '05-Leather': (1.2, 2., 12), '06-Scale': (1.5, 2., 12), '08-Brass': (1.6, 2.5, 14), '09-Plate': (1.8, 2.5, 14),
    '03-Legendary': (1.4, 2., 12), '04-Bone': (1.5, 2., 12), '07-Sphinx': (1.4, 2., 12), '14-Guardian': (1.4, 2., 12),
}


def rims(X, reach):
    """A share 0..1 for points: nothing at the open edges and the sharp corners of the surface X, everything `reach` away from them."""
    e = {}; n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-9
    for t, w in zip(X.round(1), n):
        for a, b in zip(t, np.roll(t, -1, 0)): e.setdefault((tuple(a), tuple(b)), []).append(w)
    lone = [k for k, w in e.items() if k[0] != k[1] and (k[::-1] not in e or max(a @ b for a in w for b in e[k[::-1]]) < .3)]
    if not lone: return lambda P: np.ones(len(P))
    A, B = np.array([k[0] for k in lone]), np.array([k[1] for k in lone]); D = B - A; l = (D * D).sum(1)
    def share(P):
        out = []
        for p in P: t = np.clip(((p - A) * D).sum(1) / l, 0, 1); out.append(np.sqrt((((A + D * t[:, None]) - p) ** 2).sum(1).min()))
        d = np.clip(np.array(out) / reach, 0, 1); return d * d * (3 - 2 * d)
    return share


def make(content, out, f):
    d = os.path.dirname(f); deep, fine, broad = TABLE[d]; m = bmd.load(os.path.join(content, 'set', f)); B = [np.array(b) for b in detail.pose(m)]; was = [len(q.f) for q in m.meshes]; shelf = os.path.join(REDRAWN, 'set', d); detail.refine(m); small = f.split('/')[1].startswith(('Boot', 'Glove'))        # seen from farther than they are big
    for q in m.meshes:
        n = q.file.lower().rsplit('.', 1)[0]; pic = next((x for x in os.listdir(shelf) if x.lower().startswith(n + '.')), None)
        if n.startswith(KEEP) or q.file.lower().endswith('.tga') or not pic: continue
        im = Image.open(os.path.join(shelf, pic)).convert('RGB'); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); X = np.array([P[list(t[0][:3])] for t in q.f]); a, b = thick(X, 5., 13.), rims(X, 3.5)
        swell(q, B, relief(im, fine, broad, 30.), {None: deep * (.75 if small else 1)}, 3.2 if small else 2.5, 2 if small else 3, where=lambda P: a(P) * b(P))
    os.makedirs(os.path.join(out, 'set', d), exist_ok=True); bmd.save(m, os.path.join(out, 'set', f)); print(f, was, [len(q.f) for q in m.meshes], flush=True)


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for f in sys.argv[3:] or [d + '/' + x for d in TABLE for x in sorted(os.listdir(os.path.join(content, 'set', d))) if x.lower().endswith('.bmd') and 'Helm' not in x]: make(content, out, f)
