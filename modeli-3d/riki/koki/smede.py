"""smede.py <Content> <out Content>: the forge and the anvil of Hanzo the Blacksmith (npc/251-HanzoTheBlacksmith).

The anvil was a flat wedge, the fire a flat picture in a box.  Now the anvil has a face, a heel and a horn, it
stands on a pillar of rough stone, and a heap of glowing coals lies in a forge of planks with an iron rim.  The
smith himself is rounded as in every release.  The pictures are the game's own.
"""
import copy, glob, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from golems import hull
from pilsmuri import carved
unit = detail.unit
PLACE = 'npc/251-HanzoTheBlacksmith'
grain = lambda a, wide: np.clip((wide(a.mean(-1), 1.2) - wide(a.mean(-1), 9)) / 46 + .5, 0, 1)


def add(q, x):
    v, n, t = len(q.v), len(q.n), len(q.t); q.v += x.v; q.n += x.n; q.t += x.t; q.f += [(tuple(i + v for i in f[0]), tuple(i + n for i in f[1]), tuple(i + t for i in f[2]), b'') for f in x.f]


def anvil(s):
    """x, half width, top, bottom, how square the section is."""
    S = np.array([(20, 9.5, 84.6, 80, 7), (19.3, 10.6, 85.6, 79, 9), (13, 10.8, 85.8, 78.2, 9), (10.5, 10.4, 85.8, 75, 7), (7.5, 9.4, 85.8, 72, 6), (-4, 9.4, 85.8, 72, 6), (-7.5, 10.2, 85.8, 75, 6), (-9.5, 10.4, 85.8, 78, 7), (-10.2, 9, 84.9, 78, 4), (-15, 7.8, 84.9, 77.6, 2.6), (-21, 5.8, 85.2, 78.6, 2.2), (-27, 3.2, 85.9, 81.6, 2), (-31, 1.2, 86.5, 84.6, 2), (-32, .2, 86.5, 86, 2)])
    a = np.arange(17) / 16 * 2 * np.pi + np.pi / 16; rows, tex = [], []
    for x, w, hi, lo, k in S: c, d = np.cos(a), np.sin(a); y = np.sign(c) * abs(c) ** (2 / k) * w; z = (hi + lo) / 2 + np.sign(d) * abs(d) ** (2 / k) * (hi - lo) / 2; rows.append(np.c_[np.full(17, x), -70 + y, z]); rows[-1][-1] = rows[-1][0]; tex.append(np.c_[.5 + y / 60, .62 + (x + 32) / 52 * .28 + 0 * z])
    s.grid(rows, tex, lambda i, j, p: (p - [p[0], -70, (S[i][2] + S[i][3]) / 2]) * [1, 1 / S[i][1], 2 / (S[i][2] - S[i][3])] + [1e-3 * (1 if i == 0 else -1), 0, 0])
    end = rows[0]; k = [s.point(p, (1, 0, 0), t) for p, t in zip(end[:-1], tex[0])]; [s.face(k[0], k[i], k[i + 1]) for i in range(1, 15)]


def rim(s, x0, x1, y0, y1, z):
    """An iron bar with cut edges round the top of the forge."""
    P = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]; c = np.array([(x0 + x1) / 2, (y0 + y1) / 2]); w, h = 2.1, 2.4; ring = np.array([(-w, -h * .6), (-w, h * .6), (-w * .6, h), (w * .6, h), (w, h * .6), (w, -h * .6), (w * .6, -h), (-w * .6, -h)])
    for i in range(4):
        a, b = np.array(P[i], float), np.array(P[(i + 1) % 4], float); along = unit(b - a); out = np.array([along[1], -along[0]]); out = out if out @ ((a + b) / 2 - c) > 0 else -out; L = np.linalg.norm(b - a)
        for j in range(8):
            p, q = ring[j], ring[(j + 1) % 8]; n2 = np.array([p[1] - q[1], q[0] - p[0]]); n2 = n2 if n2 @ (p + q) > 0 else -n2; n = (*(out * n2[0]), n2[1]); at = lambda e, r: (*((a if e == 0 else b) + out * r[0] + along * (r[0] if e else -r[0])), z + r[1])
            k = [s.point(at(e, r), n, (L / 50 * e, v)) for e, r, v in ((0, p, .06 + .012 * j), (1, p, .06 + .012 * j), (1, q, .072 + .012 * j), (0, q, .072 + .012 * j))]; s.face(k[0], k[1], k[2]); s.face(k[0], k[2], k[3])
        for t in np.linspace(.12, .88, 4):                   # rivets
            m = a + (b - a) * t + out * (w - .2); o = np.array([*out, 0]); x = np.array([*along, 0]); y = np.array([0, 0, 1.]); T = np.arange(7) / 6 * 2 * np.pi; R = [[np.array([*m, z]) + o * 1.3 * np.cos(f) + (x * np.cos(g) + y * np.sin(g)) * 1.3 * np.sin(f) for g in T] for f in (.05, .9, 1.57)]
            for r in R: r[-1] = r[0]
            s.grid(R, [[(.162 + .01 * np.cos(g) * f, .343 + .01 * np.sin(g) * f) for g in T] for f in (0, .5, 1)], lambda i, j, p: p - [*m, z])


def coals(s, rg):
    """Lumps of two sizes; each takes its glow from the place of the picture it lies on."""
    k = np.arange(20) + .5; h = np.arccos(1 - 2 * k / 20); a = np.pi * (1 + 5 ** .5) * k; D = np.c_[np.cos(a) * np.sin(h), np.sin(a) * np.sin(h), np.cos(h)]; F = hull(D); spots = []
    for _ in range(4000):
        x, y = rg.uniform(64, 101), rg.uniform(-47, 28)
        if all((x - u) ** 2 + (y - v) ** 2 > 33 for u, v in spots): spots.append((x, y))
    for x, y in spots:
        mid = 1 - ((x - 82.5) / 21) ** 2 * .5 - ((y + 9.5) / 40) ** 2 * .5; r = rg.uniform(3.2, 5.2); c = np.array([x, y, 66.5 + 5.5 * mid + rg.uniform(-1, 1)]); X = D * r * (1 + rg.normal(0, .13, 20))[:, None] * rg.uniform(.75, 1.15, 3); g = [s.point(c + p, p / r + [0, 0, .3], ((c[0] + p[0] - 62) / 41, 1 - (c[1] + p[1] + 49) / 79)) for p in X]
        for f in F:
            if (X[f].mean(0))[2] > -r * .45: s.face(*(g[i] for i in f))


def make(content):
    path = glob.glob(os.path.join(content, PLACE, '*.bmd'))[0]; m = bmd.load(path); B = [np.array(b) for b in detail.pose(m)]; name = lambda q: q.file.lower().split('.')[0]; part = {name(q): q for q in m.meshes}; own = ('tile_02', 'tile_03', 'fire_03'); rest = m.meshes; m.meshes = [q for q in rest if name(q) not in own]; detail.refine(m); m.meshes = rest
    for q in (part[k] for k in own): q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    box = part['tile_02']; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in box.v]); box.f = [f for f in box.f if P[f[0][0]][0] > 40]; carved(content, box, B, 1.5, 6, 8., grain, 0, PLACE, .8)
    x = copy.copy(box); s = Skin(x, B[0]); anvil(s); rim(s, 59.5, 105.5, -53.5, 34.5, 76); add(box, x)
    carved(content, part['tile_03'], B, 3.2, 6, 5.5, grain, 0, PLACE, .3)
    fire = part['fire_03']; x = copy.copy(fire); s = Skin(x, B[0]); coals(s, np.random.default_rng(3)); fire.f = fire.f[:2]; add(fire, x)
    return m, os.path.basename(path)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; m, name = make(content); folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, name)); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
