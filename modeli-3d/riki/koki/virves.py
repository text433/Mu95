"""virves.py <Content> <out Content>: the rope rails of the bridges of Devias (Object13, Object14).

The rope was a square bar and the edge of the bridge one plank with the joints painted on.  Now the rope is laid of three strands that turn round
each other and hangs in a bend, the short ropes are tied to it with a loop and to the bridge with a knot, and every plank is a plank with worn
edges.  Size, place and the game's own picture stay, and so does the carved pillar.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import clusters, pieces
from celms import Skin
from karogs import through
from ozols import find
PLACE = os.path.join('map', '02-Devias', 'objects')
SEAMS = (.045, .20, .34, .49, .70, .865, 1.045)              # the joints of the planks in the picture (bridge01.OZJ)
unit = detail.unit


def rope(s, line, r, pitch, sides, step, u, twist=0.):
    """A rope of three strands; u(s) = the place in the picture after the length s; light on top, dark below."""
    line = np.asarray(line, float); long = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; n = max(int(long[-1] / step), 3); S = np.linspace(0, long[-1], n + 1); C = np.array([[np.interp(x, long, line[:, k]) for k in range(3)] for x in S]); D = np.gradient(C, axis=0); side = np.array([1., 0, 0]); rows, tex = [], []
    for c, d, x in zip(C, D, S):
        d = unit(d); side = unit(side - d * (side @ d)); other = np.cross(d, side); a = np.linspace(0, 2 * np.pi, sides + 1); k = r * (.80 + .24 * abs(np.cos(1.5 * (a - twist - x / pitch * 2 * np.pi)))); N = np.cos(a)[:, None] * side + np.sin(a)[:, None] * other; rows.append(c + N * k[:, None]); tex.append([(u(x), .03 + .29 * (.5 - .5 * (q[2] if abs(d[2]) < .8 else q[1]))) for q in N])
    rows, tex = [[C[0]] * (sides + 1)] + rows + [[C[-1]] * (sides + 1)], [tex[0]] + tex + [tex[-1]]; s.grid(rows, tex, lambda i, j, p: p - C[i - 1] if 0 < i <= n + 1 else (C[1] - C[0]) * (1 if i else -1))


def plank(s, box, uv, edge=1.1):
    """box = (y from, y to, x from, x to, bottom at y, top at y); the side faces show the picture, as before."""
    y0, y1, x0, x1, low, high = box; e = edge; Y = [y0, y0 + e, y1 - e, y1]; ring = lambda y, k: [(x0 + k, low(y)), (x0, low(y) + k), (x0, high(y) - k), (x0 + k, high(y)), (x1 - k, high(y)), (x1, high(y) - k), (x1, low(y) + k), (x1 - k, low(y)), (x0 + k, low(y))]
    rows = [[np.array([(x0 + x1) / 2 + (x - (x0 + x1) / 2) * f, y, (low(y) + high(y)) / 2 + (z - (low(y) + high(y)) / 2) * f]) for x, z in ring(y, e)] for y, f in zip(Y, (.93, 1, 1, .93))]; rows = [[np.array([(x0 + x1) / 2, y0, (low(y0) + high(y0)) / 2])] * 9] + rows + [[np.array([(x0 + x1) / 2, y1, (low(y1) + high(y1)) / 2])] * 9]
    for i in range(5):
        for j in range(8):
            q = [rows[i][j], rows[i][j + 1], rows[i + 1][j + 1], rows[i + 1][j]]; n = np.cross(q[1] - q[3], q[2] - q[0]) if i not in (0, 4) else np.array([0, i - 2., 0]); c = np.array([(x0 + x1) / 2, (y0 + y1) / 2, (low(y0) + high(y1)) / 2]); n = n if n @ (np.mean(q, 0) - c) > 0 else -n
            k = [s.point(p, n, uv(min(max(p[1], y0 + .5), y1 - .5), p[0], p[2], n)) for p in q]; s.face(*k[:3]); s.face(k[0], k[2], k[3])


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = np.array(detail.pose(m)[0]); rg = np.random.default_rng(int(name[-2:])); q = next(x for x in m.meshes if x.file.lower().startswith('bridge01')); P = np.array([B[:3] @ [*v[2:5], 1] for v in q.v]); T = np.array([t[:2] for t in q.t]); parts = []
    for faces in pieces(q, P):
        fs = [q.f[x] if isinstance(x, (int, np.integer)) else x for x in faces]; i = np.array(sorted({k for f in fs for k in f[0][:3]})); pairs = {(a, b) for f in fs for a, b in zip(f[0][:3], f[2][:3])}; parts.append((P[i], np.array([[*P[a], *T[b]] for a, b in pairs])))
    s = Skin(q, B); beam, rail, *ties = parts; fit = lambda A, k: np.polyfit(A[:, 1], A[:, k], 1)
    def levels(p):
        Y = np.array(sorted(p[:, 1])); at = [Y[0]]
        for y in Y:
            if y - at[-1] > 25: at.append(y)
        return [p[abs(p[:, 1] - y) < 25] for y in at]
    L = np.array([(k[:, 1].mean(), k[:, 2].mean(), *np.ptp(k[:, 1:], axis=0)) for k in levels(rail[0])]); line = np.array([through(np.array([(0., y, z) for y, z in L[:, :2]]), t) for t in np.linspace(0, len(L) - 1.001, 30)]); a, b = fit(rail[1], 3); rope(s, line, 6.0, 34, 12, 5.2, lambda x: a * (line[0][1] + x * (line[-1][1] - line[0][1]) / np.linalg.norm(np.diff(line, axis=0), axis=1).sum()) + b)
    K = levels(beam[0]); by = np.array([k[:, 1].mean() for k in K]); lo, hi = (lambda y, v=np.array([k[:, 2].min() for k in K]): np.interp(y, by, v)), (lambda y, v=np.array([k[:, 2].max() for k in K]): np.interp(y, by, v)); a, b = fit(beam[1], 3); y0, y1 = beam[0][:, 1].min(), beam[0][:, 1].max(); x0, x1 = beam[0][:, 0].min(), beam[0][:, 0].max(); u0, u1 = sorted((a * y0 + b, a * y1 + b))
    cuts = sorted({(u - b) / a for n in range(-3, 4) for u in (n + x for x in SEAMS[:-1]) if u0 + .02 < u < u1 - .02} | {y0, y1})
    for p0, p1 in zip(cuts, cuts[1:]):
        k, g = rg.uniform(-.9, .9), rg.uniform(-.7, .5); top = lambda y, k=k: hi(y) + k; low = lambda y, k=k: lo(y) + k * .5; plank(s, (p0 + .25, p1 - .25, x0 + g, x1 + g, low, top), lambda y, x, z, n: (a * y + b, .43 + .38 * np.clip((x - x0) / (x1 - x0), 0, 1) if abs(n[2]) > .6 * np.linalg.norm(n) else .42 + .49 * np.clip((hi(y) - z) / max(hi(y) - lo(y), 1), 0, 1)))
    for p, _ in ties:
        y = p[:, 1].mean(); z0, z1 = p[:, 2].min(), np.interp(y, line[:, 1], line[:, 2]); foot = hi(y); u = lambda x: .29 + .42 * x / 110
        rope(s, [(0, y, max(z0, foot - 3)), (0, y, (foot + z1) / 2), (0, y, z1 - 4)], 2.7, 15, 6, 4.4, u)
        d = unit(np.array([0, *(line[np.argmin(abs(line[:, 1] - y - 9))] - line[np.argmin(abs(line[:, 1] - y + 9))])[1:]])); w = np.cross(d, [1., 0, 0])
        for shift in (-2.6, 2.6): rope(s, [np.array([0, y, z1]) + d * (shift + .9 * np.sin(t)) + np.array([1., 0, 0]) * np.cos(t) * 7.4 + w * np.sin(t) * 7.4 for t in np.linspace(0, 2 * np.pi, 13)], 2.3, 15, 6, 4.4, u)
        for z, r in ((foot + 3.4, 4.9), (foot + 7.2, 3.9)): rope(s, [(np.cos(t) * r * .55, y + np.sin(t) * r * .55, z + .6 * np.sin(t)) for t in np.linspace(0, 2 * np.pi, 9)], 2.4, 15, 6, 3.2, u)      # the knot
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in ('Object13', 'Object14'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
