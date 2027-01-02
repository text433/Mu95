"""norsikumi.py <Content> <out Content>: the lamp on a reed of Noria (Object10), the vine on the ground (Object07) and the mushroom tree (Object18).

Lamp: a round reed with raised knots, three umbels of bent arms with a bead at the end of each (they were flat discs with the arms painted on), a
round glass.  Vine: a round stem that winds the way the painted one did, tendrils that curl, and more of the same leaves.  Tree: bark and caps get
the relief of their pictures.  All colours come from the old pictures; the glow of the lamp stays the fourth part, as the game expects.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, tuksnesis
from apali import pieces
from ozols import find
PLACE, unit = os.path.join('map', '03-Noria', 'objects'), detail.unit
TREE = {'Object18': {'flower7': (4.2, 13., 4, 1.8, 11., 20., .3), 'flower9': (4., 12., 4, 1.8, 10., 22., .3)}}


class Part:
    """Collects points in the place of a mesh, on one bone each."""
    def __init__(s, q, B): s.q, s.B, s.v, s.n, s.t, s.f = q, B, [], [], [], []
    def put(s, bone, p, n, uv): R, o = s.B[bone][:3, :3], s.B[bone][:3, 3]; s.v.append((bone, 0, *(R.T @ (np.asarray(p, float) - o)))); s.n.append((bone, 0, *(R.T @ unit(np.asarray(n, float))), 0, 0)); s.t.append(tuple(uv)); return len(s.v) - 1
    def face(s, *k): s.f.append((k,) * 3 + (b'',))
    def rows(s, g, close=False):
        """Joins rows of points; the outside is where the points run to the left seen from there."""
        for a, b in zip(g, g[1:]):
            for j in range(len(a) - 1): s.face(a[j], a[j + 1], b[j + 1]); s.face(a[j], b[j + 1], b[j])
    def tube(s, bone, line, radius, sides, uv):
        """A round tube along line; radius(t), uv(t, turn 0..1)."""
        line = np.asarray(line, float); way = np.gradient(line, axis=0); g = []; side = unit(np.cross(way[0], [.3, .2, 1.] if abs(unit(way[0])[2]) < .9 else [1., 0, 0]))
        for i, p in enumerate(line):
            w = unit(way[i]); side = unit(side - w * (side @ w)); up = np.cross(w, side); t = i / (len(line) - 1)
            g.append([s.put(bone, p + (side * np.cos(a) + up * np.sin(a)) * radius(t), side * np.cos(a) + up * np.sin(a), uv(t, a / (2 * np.pi))) for a in np.linspace(0, 2 * np.pi, sides + 1)])
        s.rows(g)
    def ball(s, bone, c, r, uv, around=6, rows=4):
        g = [[s.put(bone, c + r * np.array([np.sin(h) * np.cos(a), np.sin(h) * np.sin(a), -np.cos(h)]), [np.sin(h) * np.cos(a), np.sin(h) * np.sin(a), -np.cos(h)], uv(h / np.pi, a)) for a in np.linspace(0, 2 * np.pi, around + 1)] for h in np.linspace(.02, np.pi - .02, rows + 1)]; s.rows(g)
    def store(s, file=None): s.q.v, s.q.n, s.q.t, s.q.f = s.v, s.n, s.t, s.f; s.q.file = file or s.q.file


def spots(q, B): return np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v])


def lamp(m, rg):
    B = [np.array(b) for b in detail.pose(m)]; discs, reed, glass = m.meshes[:3]; P = spots(discs, B); part = Part(discs, B)
    gold, green = (.38, .46), (.12, .20)                       # places in the picture of the reed
    for faces in pieces(discs, P):
        ids = sorted({i for f in faces for i in f[0]}); bone = discs.v[ids[0]][0]; foot = P[ids[int(np.argmin(P[ids][:, 2]))]]; rim = P[[i for i in ids if P[i][2] > foot[2] + 2]]; R, high = np.hypot(*(rim - foot)[:, :2].T).mean(), rim[:, 2].mean() - foot[2]
        for k in range(14):
            a = 2 * np.pi * k / 14 + rg.normal(0, .05); d = np.array([np.cos(a), np.sin(a), 0]); far = R * (1. if k % 2 else .80) * rg.uniform(.95, 1.05); up = high * rg.uniform(.92, 1.12) * (1. if k % 2 else 1.12); line = [foot + d * (2.6 + (far - 2.6) * t) + [0, 0, up * t ** 1.5] for t in np.linspace(0, 1, 5)]
            part.tube(bone, line, lambda t: .62 - .22 * t, 4, lambda t, u: (.05 + .25 * u, .04 + .22 * t) if t < .62 else (.05 + .2 * u, gold[0] + .04 * t)); part.ball(bone, line[-1], 1.75 if k % 2 else 1.35, lambda h, a: (.1 + .12 * a / 6.3, gold[0] + .12 * h))
        for k in range(9):                                     # the golden star in the middle
            a = 2 * np.pi * k / 9; d, s = np.array([np.cos(a), np.sin(a), 0]), np.array([-np.sin(a), np.cos(a), 0]); g = []
            for t, w in ((0, 1.2), (.5, 1.5), (1, .15)): c = foot + d * (2.4 + 5.6 * t) + [0, 0, 1.2 + 2.6 * t ** 1.4]; g.append([part.put(bone, c - s * w, [0, 0, 1.] - d * .4 - s * .4, (.3, gold[0] + .1 * t)), part.put(bone, c + [0, 0, .5 * (1 - t)], [0, 0, 1.] - d * .4, (.42, gold[0] + .1 * t)), part.put(bone, c + s * w, [0, 0, 1.] - d * .4 + s * .4, (.54, gold[0] + .1 * t))])
            n = len(part.f); part.rows(g)
            for f in part.f[n:]: part.f.append((f[0][::-1],) * 3 + (b'',))
    P = spots(reed, B); bone = reed.v[0][0]; c = (P.min(0) + P.max(0)) / 2; r = np.ptp(P[:, 0]) / 2; z0, z1 = P[:, 2].min(), P[:, 2].max(); tv = [t[1] for t in reed.t]; v0, v1 = max(tv), min(tv); part.store('filling_up03.jpg'); part = Part(reed, B)
    marks = sorted({0., 1.} | {(x + k - v0) / (v1 - v0) for k in range(-2, 3) for x in (.0, .18, .33, .375, .42, .52, .62, .67, .71, .85) if 0 < (x + k - v0) / (v1 - v0) < 1}); g = []
    for t in marks:
        v = v0 + (v1 - v0) * t; x = v % 1; knot = np.clip(1 - abs(x - .52) / .17, 0, 1); w = r * (.84 + .36 * knot ** .5 - .10 * (abs(abs(x - .52) - .19) < .045) + .05 * np.sin(x * 2 * np.pi) ** 2)
        g.append([part.put(bone, [c[0] + w * np.cos(a), c[1] + w * np.sin(a), z0 + (z1 - z0) * t], [np.cos(a), np.sin(a), 0], (a / (2 * np.pi), v)) for a in np.linspace(0, 2 * np.pi, 11)])
    part.rows(g); part.store()
    P = spots(glass, B); bone = glass.v[0][0]; c = (P.min(0) + P.max(0)) / 2; part = Part(glass, B); part.ball(bone, c, np.ptp(P[:, 2]) / 2, lambda h, a: (.5 + .5 * np.sin(np.pi * h) * np.cos(a) * .96, .5 + .5 * np.sin(np.pi * h) * np.sin(a) * .96), 12, 8); part.store()


STEM = np.array([(0, .46), (.2, .37), (.35, .30), (.5, .34), (.6, .42), (.7, .50), (.8, .56), (.9, .54), (1, .46)])            # where the painted stem runs


def vine(m, rg):
    B = [np.array(b) for b in detail.pose(m)]; strip, leaves = m.meshes; P = spots(strip, B); bone = strip.v[0][0]; at = {}
    for f in strip.f:
        for i, t in zip(f[0], f[2]): at[(round(strip.t[t][1]), round(strip.t[t][0] * 2))] = P[i]
    grid = np.array([[at[(v, u)] for u in range(3)] for v in range(-1, 4)]); spline = lambda x, t: (lambda i, f: .5 * (2 * x[i + 1] + (x[i + 2] - x[i]) * f + (2 * x[i] - 5 * x[i + 1] + 4 * x[i + 2] - x[i + 3]) * f * f + (3 * x[i + 1] - x[i] - 3 * x[i + 2] + x[i + 3]) * f ** 3))(int(min(t, len(x) - 4 - 1e-9)), t - int(min(t, len(x) - 4 - 1e-9)))
    ends = np.concatenate([[2 * grid[0] - grid[1]], grid, [2 * grid[-1] - grid[-2]]]); surf = lambda u, v: (lambda r: r[0] * (1 - 2 * u) + r[1] * 2 * u if u < .5 else r[1] * (2 - 2 * u) + r[2] * (2 * u - 1))(spline(ends, v + 1)); stem = lambda v: np.interp(v % 1, *STEM.T); part = Part(strip, B)
    V = np.linspace(-1, 2.999, 57); line = np.array([surf(stem(v), v) for v in V]); own = lambda v, u: (stem(v) + .030 * np.cos(2 * np.pi * u), v)
    part.tube(bone, line, lambda t: 1.8 * (.35 + .65 * np.sin(np.pi * np.clip(t * .92 + .04, 0, 1)) ** .5), 6, lambda t, u: own(-1 + 3.999 * t, u)); Q = []
    for k in range(17):                                        # tendrils, each curled at its end
        i = int((k + rg.uniform(.2, .8)) / 17 * 54) + 1; way = unit(line[i + 1] - line[i - 1]); side = np.cross(way, [0, 0, 1.]) * (1 if k % 2 else -1); p, d = line[i].copy(), unit(side + way * rg.uniform(.1, .9) + [0, 0, rg.uniform(.05, .45)]); long, curl, pts = rg.uniform(20, 38), rg.choice((-1, 1)) * rg.uniform(.9, 1.5), [line[i]]
        for j in range(8): step = long / 8 * (1 - .05 * j); p = p + d * step; p[2] = max(p[2], 3.); a = curl * (.10 + .13 * j); d = unit(np.array([d[0] * np.cos(a) - d[1] * np.sin(a), d[0] * np.sin(a) + d[1] * np.cos(a), d[2] * .8 - .06])); pts.append(p)
        part.tube(bone, pts, lambda t: 1.05 * (1 - .78 * t), 3, lambda t, u, v=V[i]: own(v + .1 * t, u)); Q.append((pts[3], unit(pts[3] - pts[2])))
    part.store(); part = Part(leaves, B); part.v, part.n, part.t, part.f = list(leaves.v), list(leaves.n), list(leaves.t), list(leaves.f); old = len(part.v); part.v = [tuple(v) for v in part.v]
    spots_ = [(line[i], unit(line[i + 1] - line[i - 1])) for i in rg.choice(np.arange(3, 54), 20, False)] + Q; u0, u1, v0, v1 = .385, .59, .725, .965
    V2, N2, T2, F2 = [], [], [], []; new = Part(leaves, B)
    for k, (p, way) in enumerate(spots_):                      # heart leaves folded along the middle
        a = rg.uniform(-1.3, 1.3); side = np.cross(way, [0, 0, 1.]) * rg.choice((-1, 1)); d = unit(side * np.cos(a) + way * np.sin(a) + [0, 0, rg.uniform(.1, .8)]); s = unit(np.cross(d, [0, 0, 1.])); n = np.cross(s, d); long, wide = rg.uniform(11, 17), rg.uniform(4.6, 6.6); foot = p + d * 1.5 + [0, 0, 1.2]; g = []
        for t in (0, .5, 1): c = foot + d * long * t + n * (1.8 * np.sin(np.pi * t) - 2.4 * t * t); w = np.interp(t, (0, .5, 1), (1, .88, .18)); g.append([new.put(bone, c + s * wide * e * w + n * abs(e) * 1.6 * w, n + s * e * -.35, ((u0 + u1) / 2 + (u1 - u0) / 2 * e * w, v1 - (v1 - v0) * t)) for e in (-1, 0, 1)])   # narrow at the tip: other leaves lie beside it in the picture
        new.rows(g)
    a, b, c = len(leaves.v), len(leaves.n), len(leaves.t); leaves.v = [tuple(v) for v in leaves.v] + new.v; leaves.n = [tuple(v) for v in leaves.n] + new.n; leaves.t = [tuple(v) for v in leaves.t] + new.t; leaves.f = list(leaves.f) + [(tuple(i + a for i in f[0]), tuple(i + b for i in f[1]), tuple(i + c for i in f[2]), b'') for f in new.f]


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); rg = np.random.default_rng(5)
    for name, work in (('Object10', lamp), ('Object07', vine)): m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); work(m, rg); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f), q.tex) for q in m.meshes])
    for name in TREE: bmd.save(tuksnesis.make(content, name, PLACE, TREE), os.path.join(folder, name + '.bmd'))
