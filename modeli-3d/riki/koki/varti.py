"""varti.py <Content> <out Content>: the gates: the portcullis of Devias (Object87) and of Lorencia (StoneMuWall01), and the iron gate of its graveyard
(SteelDoor01), and the spiked gates of the Dungeon (Object11, Object39).

The bars were bare boxes that ran through each other.  Now every bar has worn edges, a forged point, and an iron plate with a rivet on both sides where
two of them cross; the spikes stand on a collar.  The graveyard gate has round bars with collars and turned knobs, and its scrolls are as thick as a
bar.  Size, place and pictures stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from celms import Skin
from devmajas import PLACE
from ozols import MAP, find
from uguns import lathe
from zimes import bar
unit = detail.unit; E = np.eye(3); DUNGEON = os.path.join('map', '01-Dungeon', 'objects')


def boxes(q, B):
    """The loose pieces: (corners low, corners high, tip or None); a spike has only its foot and its tip."""
    P = np.array([B[:3, :3] @ v[2:5] + B[:3, 3] for v in q.v]); out = []
    for f in pieces(q, P):
        p = np.unique(P[sorted({i for x in f for i in x[0][:3]})].round(1), axis=0); a = int(np.argmax(np.ptp(p, 0))) if len(p) == 9 else 2; ends = [np.abs(p[:, a] - e) < 1 for e in (p[:, a].min(), p[:, a].max())]; tip = next((e for e in ends if e.sum() == 1), None) if len(p) in (5, 9) else None
        rest = p if tip is None else p[~tip]; out.append((rest.min(0), rest.max(0), None if tip is None else p[tip][0], len(p)))
    return out


def beam(s, lo, hi, tip, a, parts=6):
    """A bar along axis a with eight sides: four broad ones and worn edges between them."""
    b, c = [k for k in range(3) if k != a]; mid = (lo + hi) / 2; w, h = (hi - lo)[b] / 2, (hi - lo)[c] / 2; r = min(w, h) * .2
    ring = [(w, h - r), (w - r, h), (r - w, h), (-w, h - r), (-w, r - h), (r - w, -h), (w - r, -h), (w, r - h)]; ring = [x for k in range(8) for x in (ring[k], ring[(k + 1) % 8])]      # every side has its own corners, so that the edges stay sharp
    flat = [unit(np.array([ring[k][0] + ring[k + 1][0], ring[k][1] + ring[k + 1][1]]) / (w, h) * (1, 1)) for k in range(0, 16, 2)]
    ends = [(lo[a] + (hi[a] - lo[a]) * t, 1.) for t in np.linspace(0, 1, parts)]; point = []
    if tip is not None: way = -1 if tip[a] < lo[a] else 1; start = lo[a] if way < 0 else hi[a]; long = abs(tip[a] - start); point = [(start + way * long * t, k) for t, k in ((0, 1), (.03, .78), (.12, .78), (.16, 1.28), (.36, 1.12), (.66, .6), (1, .02))]
    for k in range(8):
        v0, v1 = (.27, .93) if k % 2 else (.955, .985); n = unit(E[b] * flat[k][0] + E[c] * flat[k][1])                       # the broad side wears the strip with the small rivets and the wood, the edge the light line
        row = lambda x, z: [E[a] * x + E[b] * (mid[b] + ring[2 * k + e][0] * z) + E[c] * (mid[c] + ring[2 * k + e][1] * z) for e in (0, 1)]; tex = lambda x: [(x * .018, v0), (x * .018, v1)]
        s.grid([row(*e) for e in ends], [tex(x) for x, _ in ends], lambda i, j, p: n)
        for (x0, z0), (x1, z1) in zip(point, point[1:]): out = n * abs(x1 - x0) + E[a] * way * (z0 - z1) * min(w, h); s.grid([row(x0, z0), row(x1, z1)], [tex(x0), tex(x1 + .01)], lambda i, j, p: out)
    for x, n, z in ((ends[0][0], -1, ends[0][1]), (ends[-1][0], 1, ends[-1][1])):                                              # the sawn ends
        if z > .5: k = [s.point(E[a] * x + E[b] * (mid[b] + ring[2 * i][0] * z) + E[c] * (mid[c] + ring[2 * i][1] * z), E[a] * n, (.3 + ring[2 * i][0] * .01, .68 + ring[2 * i][1] * .008)) for i in range(8)]; [s.face(k[0], k[i], k[i + 1]) for i in range(1, 7)]


def plate(s, c, n, x, y, w, h, thick):
    """An iron plate with a rivet; x, y = its sides, n = where it looks."""
    R = [[c + (x * i * w + y * j * h) * k + n * z for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1))] for k, z in ((1, 0), (1, thick * .6), (.9, thick))]
    for e in range(4): s.grid([[r[e], r[e + 1]] for r in R], [[(.30, v), (.62, v)] for v in (.40, .37, .34)], lambda i, j, p, e=e: unit((R[0][e] + R[0][e + 1]) / 2 - c) + n * .5 * (i > 1))
    k = [s.point(p, n, (.30 + .32 * ((p - c) @ x / w / 2 + .5), .29 + .1 * ((p - c) @ y / h / 2 + .5))) for p in R[2][:4]]; s.face(*k[:3]); s.face(k[0], k[2], k[3])
    look, s.look = s.look, lambda q, z=0: (.165 + .05 * (q @ x), .345 - .05 * (q @ y)); r = min(w, h) * .46; lathe(s, c + n * thick, n, [(0, r), (r * .45, r * .85), (r * .78, r * .45), (r * .85, .02)], 8); s.look = look


def portcullis(s, B):
    P = boxes(s.q, B); s.q.v, s.q.n, s.q.t, s.q.f = [], [], [], []; s.look = lambda q, z=0: (.35 + .3 * abs(z / 30 % 2 - 1), .68 - .2 * q[2]); flat = [p for p in P if p[3] > 5 and np.argmax(p[1] - p[0]) == 0]; high = [p for p in P if p[3] > 5 and np.argmax(p[1] - p[0]) == 2]
    for lo, hi, tip, n in P:
        if n == 5:
            c = np.array([*((lo + hi) / 2)[:2], lo[2] - 2.]); r = (hi - lo)[0] / 2; h = tip[2] - c[2]; lathe(s, c, E[2], [(-1, r * .9), (1.5, r * 1.12), (5, r * 1.12), (6.5, r * .72), (9, r * .7), (12, r * .96), (16, r * .92), (h * .6, r * .5), (h, .02)], 10)
        else: a = int(np.argmax(hi - lo)); beam(s, lo, hi, tip, a)
    for f in flat:
        for g in high:
            z, x = (f[0] + f[1])[2] / 2, (g[0] + g[1])[0] / 2
            if g[0][2] - 9 < z < g[1][2] + 9 and f[0][0] < x < f[1][0]:
                for side in (-1, 1): y = max(side * (f[1] if side > 0 else f[0])[1], side * (g[1] if side > 0 else g[0])[1]); plate(s, np.array([x, side * y, z]), E[1] * side, E[0], E[2], (g[1] - g[0])[0] / 2 * .92, (f[1] - f[0])[2] / 2 * .78, 1.5)


def spiked(s, B):
    """The gates of the Dungeon: round bars, a bevelled plate where they cross, and a cone or a rivet on it."""
    q = s.q; P = np.array([B[:3, :3] @ v[2:5] + B[:3, 3] for v in q.v]); parts = [(f, P[sorted({i for x in f for i in x[0][:3]})]) for f in pieces(q, P)]; old = list(q.v), list(q.n), list(q.t); q.v, q.n, q.t, q.f = [], [], [], []
    s.look = lambda n, z=0: (.35 + .3 * abs(z / 30 % 2 - 1), .47 + .07 * n[2]); blocks = []; cones = []
    for f, p in parts:
        lo, hi = p.min(0), p.max(0); d = hi - lo; c = (lo + hi) / 2
        if len(f) > 20:                                      # the frame round it stays as it is
            k = {}
            for x in f:
                for y in zip(*x[:3]):
                    if y not in k: k[y] = len(q.v); [o.append(src[i]) for o, src, i in zip((q.v, q.n, q.t), old, y)]
                q.f.append((tuple(k[y] for y in zip(*x[:3])),) * 3 + tuple(x[3:]))
        elif len(f) == 4 and d.max() < 25: cones.append(c); foot = np.array([c[0], hi[1], c[2]]); r = d[0] / 2; was, s.look = s.look, lambda n, z=0: (.35 + .3 * abs(z / 30 % 2 - 1), .66 + .1 * n[0]); lathe(s, foot + E[1], -E[1], [(0, r * 1.0), (1.6, r * 1.06), (3, r * .78), (4.2, r * .74), (5.6, r * .84), (9, r * .6), (d[1] + .6, .02)], 10); s.look = was
        elif len(f) == 4 and 50 < d[2] < 100: lathe(s, np.array([c[0], c[1], lo[2] - 1]), E[2], [(0, 5.4), (2.5, 5.6), (4.5, 4.0), (7, 3.4), (11, 4.7), (15, 4.4), (d[2] * .5, 2.9), (d[2] * .8, 1.5), (d[2] + 1, .02)], 9)
        elif max(d[0], d[2]) > 150 and min(d) < 8: a = 0 if d[0] > d[2] else 2; lathe(s, c * (1 - E[a]) + E[a] * lo[a], E[a], [(t * d[a], 2.8) for t in np.linspace(0, 1, 9)], 8)
        elif max(d) > 150: beam(s, lo, hi, None, 0)
        else: blocks.append((lo, hi, c, d)); beam(s, lo, hi, None, 2 if d[2] >= d[1] else 1, 2)
    for lo, hi, c, d in blocks:
        for side in (-1, 1):
            if d[2] > 10 and not any(side < 0 and np.linalg.norm((c - k)[[0, 2]]) < 3 for k in cones): was, s.look = s.look, lambda n, z=0: (.165 + .05 * n[0], .345 - .05 * n[2]); lathe(s, np.array([c[0], hi[1] if side > 0 else lo[1], c[2]]), E[1] * side, [(0, 3.9), (1.2, 3.5), (2.4, 2.1), (2.8, .02)], 8); s.look = was


def graveyard(m, B):
    q, card = m.meshes[:2]; P = boxes(q, B); s = Skin(q, B); s.look = lambda n, z=0: (.13 + .27 * abs(np.arctan2(n[1], n[0] + n[2]) / np.pi), .5 + .3 * abs(z / 40 % 2 - 1))
    for lo, hi, tip, n in P:
        a = int(np.argmax(hi - lo)); c = (lo + hi) / 2; long = hi[a] - lo[a]; foot = c * (1 - E[a]) + E[a] * lo[a]
        if long < 50: lathe(s, foot + E[2] * 0, E[2], [(-1, 3.5), (1, 5.6), (3.5, 5.6), (5, 3.4), (7.5, 4.6), (12, 6.7), (16, 6.6), (20, 4.7), (24, 2.9), (26, 3.5), (28, 2.3), (long, .02)], 12); continue
        r = 3.7 if a == 2 else 2.9; rings = [(0, r), *((t * long + d, r * k) for t in ((.28, .5, .72) if a == 2 else (.02, .98)) for d, k in ((-3.2, 1), (-2.6, 1.45), (0, 1.6), (2.6, 1.45), (3.2, 1))), (long, r)]; lathe(s, foot, E[a], rings, 8)
    old = [[list(x) for x in k] for k in (card.v, card.n, card.t)], list(card.f); (v, n, t), faces = old; card.v, card.n, card.t, card.f = [], [], [], []
    for side in (-1, 1):                                    # the scrolls: two sheets with the thickness of a bar between them
        k, l = len(card.v), len(card.n); card.v += [(x[0], x[1], *(np.array(x[2:5]) + B[:3, :3].T @ E[1] * side * 1.1)) for x in v]; card.n += [tuple(x) for x in n]; card.t += [tuple(x) for x in t] if side < 0 else []; card.f += [(tuple(i + k for i in f[0]), tuple(i + l for i in f[1]), *f[2:]) for f in faces]


HOME = {'Object87': PLACE, 'Object11': DUNGEON, 'Object39': DUNGEON}


def make(content, name):
    m = bmd.load(find(os.path.join(content, HOME.get(name, MAP)), name + '.bmd')); B = np.array(detail.pose(m)[0])
    if name == 'SteelDoor01': graveyard(m, B); return m
    for q in m.meshes:
        if q.file.lower().startswith(('tile_02', 'wire_')): s = Skin.__new__(Skin); s.q, s.R, s.o, s.bone = q, B[:3, :3], B[:3, 3], 0; (spiked if q.file.lower().startswith('wire_') else portcullis)(s, B)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for name in sys.argv[3:] or ('Object87', 'StoneMuWall01', 'SteelDoor01', 'Object11', 'Object39'): folder = os.path.join(out, HOME.get(name, MAP)); os.makedirs(folder, exist_ok=True); m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
