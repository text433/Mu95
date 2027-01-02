"""apmales.py <Content> <out Content>: the low stone borders of Lorencia (Fence02, Fence03, Fence04).

They were three-sided bars.  Now they are laid of single stones with a foot that carries the ornament,
a small step, and a rounded edge, every stone a little out of line with the next one.  Places, sizes,
the picture and the part of it on every side stay the game's own.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from ozols import MAP, find
# the section: across, height, row of the picture; the front is at -7 on the ground and the back at 20, as it was
SECTION = [(-8.2, -2, .985), (-7.4, 2.2, .94), (-2.0, 9.6, .71), (-.4, 11.0, .675), (1.9, 11.3, .655), (3.0, 12.2, .63), (10.6, 20.4, .41), (11.6, 22.2, .36), (13.4, 23.4, .33), (13.5, 23.5, .035), (18.6, 23.6, -.11), (20.2, 22.9, -.15), (20.3, 22.8, .335), (20.6, 20.5, .40), (20.6, -1, .985)]


def stones(skin, place, start, end, u0, rg, size=50., per=.02635):
    """A row of stones; place(along, across, height) gives a point of the model; start and end may depend on `across` (a mitred corner)."""
    S = np.array(SECTION); s, e = (f if callable(f) else (lambda a, v=f: v) for f in (start, end)); length = e(7) - s(7); n = max(1, int(round(length / size)))
    mid = np.array([7., 10.])
    for k in range(n):
        lift, push, turn = rg.normal(0, .35), rg.normal(0, .4), rg.normal(0, .006); rows, tex = [], []
        for f, inset, shrink in ((0, .35, .93), (0, 1.5, 1.), (.5, 0, 1.), (1, -1.5, 1.), (1, -.35, .93)):
            row = []
            for a, h, _ in S:
                lo, hi = (s(a) if i == 0 else e(a) if i == n else s(7) + length * i / n for i in (k, k + 1)); along = lo + (hi - lo) * f + inset
                wear = 0 if f != .5 or h < 15 else rg.normal(0, .25); aa, hh = mid + (np.array([a, h]) - mid) * (shrink if h > 1 else 1)
                row.append((along, aa + push + turn * (along - (lo + hi) / 2), hh + (lift if h > 1 else 0) + wear))
            rows.append(row); tex.append([(u0 + along * per, v) for (along, *_), (_, _, v) in zip(row, S)])
        P = np.array([[place(*p) for p in r] for r in rows]); T = np.array(tex); centre = np.array([place(*(np.array(r)[:, 0].mean(), 7, 9)) for r in rows])
        for a, b in ((0, 9), (9, 12), (12, len(S))): skin.grid(P[:, a:b], T[:, a:b], lambda i, j, p: p - centre[i])        # front, top and back have different parts of the picture
        for r, way in ((0, -1), (-1, 1)):                   # the ends of the stone, seen in the joint
            d = centre[r] - centre[2]; c = skin.point(centre[r], d, (u0 + .1, .71)); ring = [skin.point(p, d, (u0 + .1 + (x[0] - 7) * per, (.69 + .03 * (x[1] > 12)))) for p, x in zip(P[r], S)]
            for i, j in zip(ring, ring[1:] + ring[:1]): skin.face(c, i, j)


def make(content, name):
    rg = np.random.default_rng({'Fence02': 2, 'Fence03': 3, 'Fence04': 4}[name]); m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = np.array(detail.pose(m)[0]); skin = Skin(m.meshes[0], B)
    if name == 'Fence02':                                   # the corner of a border
        stones(skin, lambda l, a, h: (l, a - 49, h), -50., lambda a: 50 - a, 4.37, rg, 47)
        stones(skin, lambda l, a, h: (50 - a, l, h), lambda a: a - 49, 51., 4.37, rg, 47)
    else: stones(skin, lambda l, a, h: (l, a, h), *((-100., 100., -2.2) if name == 'Fence03' else (-50., 50., 2.)), rg)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Fence02', 'Fence03', 'Fence04'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
