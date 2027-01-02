"""kamanas.py <Content> <out Content>: the small sledge and the big sleigh of Devias (Object72, Object73).

It was a bent board between two flat pictures of runners.  Now it has separate boards with worn edges between two iron sheets with rivets, and runners
of round iron that curl up in front, on real posts.  On the sleigh the carving, the boards and their iron were painted; now they stand out of the
sides as deep as the picture shows, and the snow lies on it in soft heaps.  Places, size and pictures stay.
"""
import copy, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from celms import Skin
from zimes import smooth
from devmajas import PLACE
from ozols import find
from pilsmuri import carved
unit = detail.unit
SEAMS = .07, .106, .208, .302, .397, .41                     # the joints of the boards in the picture


def along(path, v):
    """Points at the places v (0..1) of a bent line given as (place, y, z)."""
    path = np.array(path); return np.stack([np.interp(v, path[:, 0], path[:, i]) for i in (1, 2)], -1)


def strip(s, x0, x1, line, v, thick, u, r=.55):
    """A board across x0..x1 that follows the line (y, z), rounded at its long edges; u: its piece of the picture."""
    line = np.asarray(line, float); d = np.gradient(line, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]; n = np.stack([-d[:, 1], d[:, 0]], -1); n *= np.sign(n[:, 1].mean())
    ring = [(x0, -thick), (x0, -r), (x0 + r * .3, -r * .3), (x0 + r, 0), (x1 - r, 0), (x1 - r * .3, -r * .3), (x1, -r), (x1, -thick), (x0, -thick)]; f = lambda x: u[0] + (u[1] - u[0]) * (.04 + .92 * (x - x0) / (x1 - x0)); mid = np.c_[np.full(len(line), (x0 + x1) / 2), line - n * thick / 2]
    P = [[(x, *(p + m * h)) for x, h in ring] for p, m in zip(line, n)]; T = [[(f(x), w) for x, h in ring] for w in v]; s.grid(P, T, lambda i, j, p: p - mid[i])
    for i in (0, -1): c = np.r_[0, d[i] * (1 if i else -1)]; s.grid([P[i], [mid[i]] * len(ring)], [T[i]] * 2, lambda *_, c=c: c)


def bar(s, line, a, b, uv, sides=8):
    """A bar of oval section along a line; uv(t): the place in the picture for the side t (0 is up)."""
    line = np.asarray(line, float); d = np.gradient(line, axis=0); t = np.arange(sides + 1) / sides * 2 * np.pi; x = np.array([1., 0, 0]); P, T = [], []
    for p, e in zip(line, d): y = unit(np.cross(unit(e), x)); y = y if y[2] > 0 or abs(y[2]) < .3 and y[1] < 0 else -y; P.append(p + np.sin(t)[:, None] * x * a + np.cos(t)[:, None] * y * b); T.append([uv(k) for k in t])
    s.grid(P, T, lambda i, j, p: p - line[i])
    for i, c in ((0, d[0] * -1), (-1, d[-1])): s.grid([P[i], [line[i]] * len(t)], [T[i]] * 2, lambda *_, c=c: c)


def head(s, c, n, size, uv):
    """A rivet."""
    n = unit(n); x = np.array([1., 0, 0]); y = np.cross(n, x); t = np.arange(9) / 8 * 2 * np.pi
    s.grid([[c + (x * np.cos(k) + y * np.sin(k)) * size * r + n * h * size for k in t] for r, h in ((1, -.1), (.86, .3), (.5, .55), (.02, .65))], [[(uv[0] + .016 * r * np.cos(k), uv[1] + .016 * r * np.sin(k)) for k in t] for r in (1, .86, .5, .02)], lambda i, j, p: p - c + n * .2)


def sledge(m, B):
    wood, iron = m.meshes; s, k = Skin(wood, B[0]), Skin(iron, B[0]); rg = np.random.default_rng(72); x = lambda u: -19 + (u - .07) / .34 * 41.3
    bed = [(0, 43.4, 34.6), (.045, 38.5, 32.2), (.11, 32.8, 30.0), (.4, 7, 29.6), (.79, -25.1, 30.0), (.84, -30.0, 32.2), (.88, -33.6, 36.0), (.93, -37.3, 42.0), (1, -41.5, 49.2)]
    for a, b in zip(SEAMS, SEAMS[1:]): v = np.linspace(.088, .772, 9); low = np.array([0, rg.uniform(-.5, .25)]); strip(s, x(a) + .25, x(b) - .25, along(bed, v) + low, v, 2.6, (a, b), min(.55, (x(b) - x(a)) / 5))
    for v0, v1, n in ((0, .096, 4), (.765, 1, 9)):
        v = np.linspace(v0, v1, n); line = along(bed, v); up = np.array([0, .9]); strip(s, -19.6, 22.9, line + up, np.clip(v, .008, .992), 4.2, (.07, .41), .8)
    for u, v in ((.085, .032), (.402, .032), (.085, .797), (.402, .797), (.085, .952), (.402, .952), (.243, .952), (.243, .797)):
        p, q = along(bed, np.array([v - .01, v + .01])); d = unit(np.r_[0, q - p]); n = np.cross(d, (1, 0, 0)); n = n if n[2] > 0 else -n; head(s, np.r_[x(u), (p + q) / 2] + n * .8 + [0, 0, .2], n, 1.7, (.403 if u > .2 else .08, v))
    v = np.array([.11, .77]); line = along(bed, np.linspace(.1, .78, 5)) - [0, 2.6]                                         # two beams under the boards
    for a in (-19., 22.):
        side = np.sign(a); strip(s, *sorted((a - side * .2, a - side * 3.4)), line, np.linspace(.79, .97, 5), 2.2, (.1, .2), .5)
        dark = lambda t: (.25 + .01 * np.sin(t), .782 + .07 * np.clip(.5 - .5 * np.cos(t), 0, 1)); foot = lambda y, z: (a - side * 1.6, y, z)
        run = smooth([foot(33.5, 3.4), foot(30, 2.0), foot(18, 1.5), foot(0, 1.5), foot(-15, 1.5), foot(-21.5, 2.6), foot(-25.6, 7), foot(-27.2, 13), foot(-25.8, 19.5), foot(-22.6, 23.0), foot(-19.8, 21.6), foot(-19.9, 18.6)], 34); bar(k, run, 1.5, 1.5, dark)
        for y in (-3.5, 20): bar(k, [foot(y, 1.5), foot(y, 9), foot(y, 18), foot(y, 27.5)], 1.3, 2.0, lambda t: (.42 + .02 * np.sin(t), .60 + .09 * np.cos(t) ** 2)); bar(k, [foot(y, 3.0), foot(y, 5.4)], 2.0, 2.7, dark)
        bar(k, [foot(-3.5, 17), foot(8, 23), foot(20, 17)], .8, .8, dark, 6)


def wood(a, wide):
    L = a @ (.299, .587, .114); far = wide(L, 10.); return np.clip((wide(L, 1.3) - far) / 30, -1, 1) + .5 * np.clip((wide(L, 3.) - far) / 22, -1, 1)


def heaps(a, wide):
    n = np.random.default_rng(73).normal(size=(128, 128)); n = wide(n, 7.); return .75 + .3 * n / n.std()


def sleigh(content, m, B):
    for q in m.meshes:
        q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
        if not q.file.lower().startswith('sky'): carved(content, q, B, 8.5, 7, 9., heaps, 0, PLACE); continue
        P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); parts = pieces(q, P); legs = copy.deepcopy(q); q.f = [f for g in parts if len(g) in (78, 14) for f in g]; legs.f = [f for g in parts if len(g) not in (78, 14) for f in g]; carved(content, q, B, 1.6, 7, 6.5, wood, .4, PLACE, .9)
        v, n, t = len(q.v), len(q.n), len(q.t); q.v += legs.v; q.n += legs.n; q.t += legs.t; q.f += [(tuple(i + v for i in f[0]), tuple(i + n for i in f[1]), tuple(i + t for i in f[2]), *f[3:]) for f in legs.f]


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in ('Object72', 'Object73'):
        m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; sledge(m, B) if name == 'Object72' else sleigh(content, m, B); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
