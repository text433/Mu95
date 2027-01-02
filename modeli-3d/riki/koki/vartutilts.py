"""vartutilts.py <Content> <out Content>: the stone bridge at the gates of Lorencia (Bridge01).

The parapet was one long box with a coping and a sunk panel painted on it, and a square post at each end.  Now the coping is a row of stones with
worn edges that stands out over the panel, the panel is set back, and the posts have a foot and a cap.  Every part keeps the height it has in the
picture (bridge_01), and its place in it.  The lions and the arches get the finer shape of detail.py.
"""
import copy, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from ozols import MAP, find
from celms import Skin
from zimes import quad
unit = detail.unit
rg = np.random.default_rng(80)
V = lambda z: float(np.interp(z, (15, 20, 50, 53, 75, 99), (.325, .305, .197, .184, .108, .01)))        # height -> place in the picture


def block(s, prof, cx, y0, y1, u0, u1, cap=True, worn=.35, edge=1.1, n=4):
    """A stone along y; prof = its outline (x from the middle, z), convex, going round with the outside on the right."""
    prof = np.array(prof, float); c = prof.mean(0); Y = np.r_[y0, y0 + edge, np.linspace(y0 + edge, y1 - edge, n + 1)[1:-1], y1 - edge, y1]; rings = []
    for i, y in enumerate(Y):
        p = c + (prof - c) * (1 - np.array(edge / np.abs(prof - c).max(0).clip(4)) * .8) if i in (0, len(Y) - 1) else prof - np.sign(prof - c) * np.abs(rg.normal(0, worn, prof.shape)) * [1, .6]
        rings.append(np.c_[cx + p[:, 0], np.full(len(p), y), p[:, 1]])
    U = np.interp(Y, (y0, y1), (u0, u1)); k = len(prof)
    for a in range(k):
        b = (a + 1) % k; d = prof[b] - prof[a]; n_ = unit(np.array([d[1], 0, -d[0]])); flat = abs(n_[2]) > .9
        if n_[2] < -.9: continue                               # nobody sees the underside
        for i in range(len(Y) - 1):
            P = [rings[i][a], rings[i + 1][a], rings[i + 1][b], rings[i][b]]; m = unit(n_ + np.array([0, -1.0 if i == 0 else 1.0 if i == len(Y) - 2 else 0, 0]) * .6)
            v = (lambda p: .112 + .066 * np.clip((p[0] - cx + 17) / 34, 0, 1)) if flat else (lambda p: V(p[2])); quad(s, P, m, [(U[i + e], v(p)) for e, p in zip((0, 1, 1, 0), P)])
    if cap:
        for i, w in ((0, -1), (len(Y) - 1, 1)):
            t = [s.point(p, (0, w, 0), (U[i], V(p[2]))) for p in rings[i]]
            for a in range(1, k - 1): s.face(t[0], t[a], t[a + 1])


def post(s, cx, cy, wx, wy):
    prof = [(1.5, 15), (1.5, 22.5), (-.4, 24.5), (-.4, 83.5), (1.9, 86.5), (1.9, 94), (.2, 96), (-7, 99.2)]; C = np.array([(-1, -1), (1, -1), (1, 1), (-1, 1)]); rings = []
    for g, z in prof:
        r = C * [wx + g, wy + g]; rings.append(np.c_[r + [cx, cy] - C * np.abs(rg.normal(0, .25, (4, 2))), np.full(4, z)])
    for (g0, z0), (g1, z1), a, b in zip(prof, prof[1:], rings, rings[1:]):
        for i in range(4):
            j = (i + 1) % 4; o = np.array([*(C[i] + C[j]) / 2, 0]); n = unit(o * (z1 - z0) + [0, 0, g0 - g1]); N = np.array([unit(n + .22 * np.array([*C[q], 0])) for q in (i, j, j, i)])
            quad(s, [a[i], a[j], b[j], b[i]], N, [(.006, V(z0)), (.114, V(z0)), (.114, V(z1)), (.006, V(z1))])
    quad(s, list(rings[-1]), (0, 0, 1), [(.43, .76), (.54, .76), (.54, .54), (.43, .54)])


def make(content):
    m = bmd.load(find(os.path.join(content, MAP), 'Bridge01.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); keep = []
    for f in pieces(q, P):
        if len(f) in (6, 10) and P[[i for g in f for i in g[0]]][:, 2].min() > 10: bone = q.v[f[0][0][0]][0]; continue        # the parapet and its posts
        keep += f
    q.f = keep; detail.refine(m); h = copy.copy(q); s = Skin(h, B[bone], bone); ends = np.linspace(-351, 352, 7)
    for i, (a, b) in enumerate(zip(ends, ends[1:])):         # the coping
        g, d, u = .7, rg.uniform(-.5, .5), rg.uniform(.15, .62); w = 17.3 + rg.uniform(-.5, .4); t = 75.3 + rg.uniform(-.5, .5); u = (u, u + .34)[:: 1 if i % 2 else -1]
        block(s, [(-12.5, 49.5), (12.5, 49.5), (w, 54), (w, t - 3), (w - 2.6, t), (2.6 - w, t), (-w, t - 3), (-w, 54)], 16 + d, a + g, b - g, *u)
    for i, (a, b) in enumerate(zip(np.linspace(-351, 352, 5), np.linspace(-351, 352, 5)[1:])):       # the panel, and the foot under it
        u = ((.14, .51), (.61, .98), (.51, .14), (.98, .61))[i]; block(s, [(-13, 15), (13, 15), (13, 51), (-13, 51)], 16, a, b, *u, cap=False, worn=.25, edge=.6); block(s, [(-16.8, 14.5), (16.8, 14.5), (16.8, 17.8), (12.8, 21.5), (-12.8, 21.5), (-16.8, 17.8)], 16, a + .5, b - .5, *u)
    for y in (-375, 376): post(s, 16, y, 25, 24)
    a, b, c = len(q.v), len(q.n), len(q.t); q.v, q.n, q.t, q.f = list(q.v) + h.v, list(q.n) + h.n, list(q.t) + h.t, list(q.f) + [(tuple(i + a for i in f[0]), tuple(i + b for i in f[1]), tuple(i + c for i in f[2]), *f[3:]) for f in h.f]; return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True); m = make(content); bmd.save(m, os.path.join(folder, 'Bridge01.bmd')); print('Bridge01', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
