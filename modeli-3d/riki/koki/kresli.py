"""kresli.py <Content> <out Content>: the armchair and the bench of the castle hall of Devias (Object23, Object26).

They were bare boxes.  Now the posts are turned, with a gilded ring wherever the picture has its gold and a knob on top, the arms end in a scroll, the
back has an arched crest, the seat is a worn board, and the chair stands on a plinth.  Every part wears the spot of the game's own picture that was
there before.  Size and place stay.
"""
import os, sys
import numpy as np
import shapely
from shapely.geometry import Polygon
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts
from celms import Skin
from devmajas import PLACE
from krogs import turned
from ozols import find
unit = detail.unit; E = np.eye(3)


class Paint:
    """Where on the picture a spot of the old model was."""
    def __init__(self, m, B): self.g = [(g, np.array([B[g['bone']][:3] @ [*g['q'].v[i][2:5], 1] for f in g['faces'] for i in g['q'].f[f][0][:3]])) for g in jumts.groups(m, B, '')]

    def group(self, c, n):
        def far(g, P): out = np.maximum(0, np.maximum(P.min(0) - c, c - P.max(0))); return 1.6 * (1 - g['n'] @ n) + .02 * np.linalg.norm(out) + .03 * abs((c - g['M'][2]) @ g['n'])
        return min(self.g, key=lambda x: far(*x))[0]

    def at(self, g, p): return np.linalg.lstsq(g['M'][:2].T, np.asarray(p) - g['M'][2], rcond=None)[0]


def sheet(s, paint, rows, N):
    """Rows of points with their normals; every square looks up its own spot of the picture."""
    for i in range(len(rows) - 1):
        for j in range(len(rows[0]) - 1):
            k = [(i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j)]; P = [rows[a][b] for a, b in k]; n = unit(sum(N[a][b] for a, b in k)); g = paint.group(np.mean(P, 0), n); q = [s.point(p, N[a][b], paint.at(g, p)) for p, (a, b) in zip(P, k)]; s.face(*q[:3]); s.face(q[0], q[2], q[3])


def plank(s, paint, outline, axis, lo, hi, r=1.1):
    """A board cut out along an outline; axis = the way through it."""
    o = np.array(outline, float); o = o if Polygon(o).exterior.is_ccw else o[::-1]; b, c = [k for k in range(3) if k != axis]; put = lambda p, z: E[b] * p[0] + E[c] * p[1] + E[axis] * z
    e = np.roll(o, -1, 0) - o; e /= np.linalg.norm(e, axis=1)[:, None]; way = np.c_[e[:, 1], -e[:, 0]]; out = np.array([unit(way[k - 1] + way[k]) / max(.5, unit(way[k - 1] + way[k]) @ way[k]) for k in range(len(o))]); ring = lambda d: o - out * d; close = lambda x: np.vstack([x, x[:1]])
    layers = [(lo, r, -1), (lo + r * .3, r * .3, -.8), (lo + r, 0, 0), (hi - r, 0, 0), (hi - r * .3, r * .3, .8), (hi, r, 1)]; rows = [[put(p, z) for p in close(ring(d))] for z, d, _ in layers]; N = [[unit(put(w, 0) * (1 - abs(t) * .75) + E[axis] * t) for w in close(out)] for _, _, t in layers]; sheet(s, paint, rows, N)
    inner = ring(r); know = [tuple(np.round(p, 6)) for p in inner]
    for z, t in ((lo, -1), (hi, 1)):
        g = paint.group(put(inner.mean(0), z), E[axis] * t); k = {p: s.point(put(q, z), E[axis] * t, paint.at(g, put(q, z))) for p, q in zip(know, inner)}
        for f in shapely.constrained_delaunay_triangles(Polygon(know)).geoms: s.face(*(k[tuple(np.round(x, 6))] for x in f.exterior.coords[:3]))


def block(s, paint, lo, hi, profile, r=1.3):
    """A box that is narrower or wider at some heights: profile = (height, how much wider)."""
    (x0, y0), (x1, y1) = lo, hi; rows, N = [], []; c = np.array([(x0 + x1) / 2, (y0 + y1) / 2, 0])
    for z, w in profile:
        a, b = (x1 - x0) / 2 + w, (y1 - y0) / 2 + w; p = [(a, r - b), (a, 0), (a, b - r), (a - r, b), (0, b), (r - a, b), (-a, b - r), (-a, 0), (-a, r - b), (r - a, -b), (0, -b), (a - r, -b), (a, r - b)]; rows.append([c + [*q, z] for q in p]); N.append([unit(np.array([np.sign(q[0]) * (abs(q[0]) > a - r * .5), np.sign(q[1]) * (abs(q[1]) > b - r * .5), 0]) + 1e-9) for q in p])
    w = np.array([w for _, w in profile]); z = np.array([z for z, _ in profile]); slope = np.gradient(w) / np.maximum(np.gradient(z), .3); N = [[unit(n - E[2] * np.clip(k, -1.5, 1.5)) for n in row] for row, k in zip(N, slope)]; sheet(s, paint, rows, N)


def post(s, x, y, high, gold, size, us, vs, knob=15.):
    """A turned post: square below, a ring at every height in `gold`, and a knob on top."""
    shape = [(0, size * 1.05, 9), (2.5, size * 1.05, 9), (4, size * .92, 9)]
    for z in gold: shape += [(z - 3.4, size * .92, 9), (z - 2.6, size * 1.14, 5), (z, size * 1.22, 4), (z + 2.6, size * 1.14, 5), (z + 3.4, size * .92, 9)]
    k = high - knob; shape = [q for q in shape if q[0] < k - 3] + [(k - 2, size * .92, 9), (k - 1, size * 1.2, 5), (k + .6, size * 1.2, 5), (k + 1.6, size * .6, 2), (k + 3, size * .62, 2), (k + 5.5, size * 1.0, 2), (k + 8, size * 1.08, 2), (k + 10.5, size * .82, 2), (k + 12.5, size * .4, 2), (high, size * .06, 2)]
    turned(s, (x, y, 0), (x, y, high), [(z / high, r, p) for z, r, p in shape], us, vs, 8)


def arc(f, a, b, n): return [(t, f(t)) for t in np.linspace(a, b, n)]


def chair(s, paint):
    for x in (-15, 15): post(s, x, 20.1, 151.6, (21.6, 57.6, 93.7), 3.55, (.24, .34) if x < 0 else (.66, .76), (2.6, -1.6))
    block(s, paint, (-19.7, -22.4), (19.5, 18.5), [(0, 1.6), (3.5, 1.6), (4.6, .9), (5.6, 0), (33.5, 0), (34.6, .9), (36.4, 1.5), (39.4, 1.7)])
    plank(s, paint, [(-35, -25.0), (-33.5, -26.4), (33.5, -26.4), (35, -25.0), (35, 23.1), (-35, 23.1)], 2, 39.3, 47.3, 1.5)
    side = [(23.1, 45), (23.1, 77.9), (20, 78), *arc(lambda y: 77.6 - 3.6 * np.sin((20 - y) / 36 * np.pi), 17, -12, 6), (-16, 77.0), (-21, 78.2), (-25, 76.6), (-27.4, 72.6), (-27, 68.4), (-24.6, 65.4), (-23.4, 61), (-23.8, 54), (-25.6, 48), (-25.6, 45)]
    for a, b in ((-35, -28.6), (28.6, 35)): plank(s, paint, side, 0, a, b, 1.4)
    plank(s, paint, [(-12.6, 57.4), (12.6, 57.4), (12.6, 117), (-12.6, 117)], 1, 19.4, 22.2, .6)
    plank(s, paint, [(-12.4, 115.6), (12.4, 115.6), (12.4, 121.2), (9.5, 121.8), (6.5, 123.6), (3.4, 126.6), (0, 127.8), (-3.4, 126.6), (-6.5, 123.6), (-9.5, 121.8), (-12.4, 121.2)], 1, 17.3, 23.2, 1.2)


def bench(s, paint):
    for x in (-97, 95.5):
        post(s, x, 20.5, 118, (16, 60), 3.6, (.85, 1.0), (1.4, -.95), 14.)
        turned(s, (x, -21, 0), (x, -21, 40), [(0, 2.6, 2), (.04, 3.3, 2), (.10, 3.3, 2), (.14, 2.3, 2), (.42, 3.4, 2), (.52, 3.5, 2), (.56, 2.5, 2), (.60, 3.5, 2), (.65, 3.5, 2), (.69, 2.8, 3), (.74, 3.7, 9), (1, 3.7, 9)], (.03, .17), (1.4, .62), 8)
    plank(s, paint, [*((x, -26.0) for x in np.linspace(-101.6, 100.1, 5)), (100.1, 23.5), *((x, 23.5) for x in np.linspace(100.1, -101.6, 5)[1:])], 2, 39.3, 47.3, 1.5)
    crest = [(x, 108.6 + 2.6 * max(0, np.cos((x + .9) / 187.3 * 6 * np.pi)) ** 1.5) for x in np.linspace(92.7, -94.6, 25)]
    plank(s, paint, [(-94.6, 103.8), (92.7, 103.8), *crest], 1, 17.6, 23.6, 1.2)
    for z0, z1, y0, y1, r in ((71.9, 77.5, 17.7, 23.5, 1.2), (76, 105, 19, 22.2, .5), (22.4, 28, 17.9, 23.4, 1.2), (22.4, 28, -24.2, -18.7, 1.2)): plank(s, paint, [(-94.6, z0), (-1, z0), (92.7, z0), (92.7, z1), (-1, z1), (-94.6, z1)], 1, y0, y1, r)


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; paint = Paint(m, B)
    for g, _ in paint.g: g.pop('q')
    {'Object23': chair, 'Object26': bench}[name](Skin(m.meshes[0], B[0]), paint); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object23', 'Object26'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
