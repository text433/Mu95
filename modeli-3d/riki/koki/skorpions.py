"""skorpions.py <Content> <out Content>: the Chain Scorpion of Noria (monster/21-ChainScorpion).

The round scales and the green ribs of its shells were only painted; now they stand out of every shell.  The
tail was a stick with three sides, now it is a chain of thick joints with a round, hooked sting.  Every part
stays on its bone and keeps its place in the picture, so the colours and the movement do not change.
"""
import copy, glob, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from celms import Skin
from pilsmuri import carved
from zimes import smooth
unit = detail.unit
PLACE = 'monster/21-ChainScorpion'


def scales(a, wide):
    L = a.max(-1); return np.clip((wide(L, 1.6) - wide(L, 7)) / 34 + .5, 0, 1)


def tail(s, B, P, old, name):
    """From the last shell up to the sting; rings near the root stay on the bone of the last shell."""
    line = smooth([(0, 52, 9), (0, 60, 8.5), (0, 71, 13), (0, 79.5, 23), (0, 82.6, 36), (0, 83.5, 49), (0, 81.5, 60), (0, 78, 67)], 33); t = np.linspace(0, 1, 33); beads = 8
    r = np.interp(t, (0, .3, 1), (5.0, 4.2, 2.7)) * (.74 + .36 * abs(np.sin(np.pi * beads * t)) ** .6); along = np.gradient(line, axis=0); a = np.arange(11) / 10 * 2 * np.pi
    def ring(c, d, r, squash=1.): d = unit(d); x = np.array([1., 0, 0]); y = np.cross(d, x); return c + (np.cos(a)[:, None] * x * squash + np.sin(a)[:, None] * y) * r
    def put(rows, mid, tex, bones):
        k = []
        for i, (R, m) in enumerate(zip(rows, mid)):
            s.bone = bones[i]; s.R, s.o = B[s.bone][:3, :3], B[s.bone][:3, 3]; d = rows[min(i + 1, len(rows) - 1)] - rows[max(i - 1, 0)]; e = np.roll(R[:-1], -1, 0) - np.roll(R[:-1], 1, 0); n = np.cross(e, d[:-1]); n = np.where(((n * (R[:-1] - m)).sum(1) < 0)[:, None], -n, n); k.append([s.point(R[j], n[j % 10] if np.linalg.norm(n[j % 10]) > 1e-6 else R[j] - m, tex(i, j)) for j in range(11)])
        for i in range(len(rows) - 1):
            for j in range(10): s.face(k[i][j], k[i][j + 1], k[i + 1][j + 1]); s.face(k[i][j], k[i + 1][j + 1], k[i + 1][j])
    half = lambda j: abs(1 - 2 * j / 10)
    put([ring(c, d, q) for c, d, q in zip(line, along, r)], line, lambda i, j: (.97 - .40 * half((j + 2.5) % 10), .06 + .88 * (t[i] * beads / 2 % 1)), [old[0] if x[1] < 58 else old[1] for x in line])
    tip = smooth([(0, 80, 62), (0, 77.5, 68), (0, 74, 75), (0, 69.5, 84), (0, 67, 93)], 13); u = np.linspace(0, 1, 13); w = np.interp(u, (0, .12, .34, .6, .85, 1), (2.4, 5.2, 7.0, 4.4, 1.8, .15))
    put([ring(c, d, q, 1.15) for c, d, q in zip(tip, np.gradient(tip, axis=0), w)], tip, lambda i, j: (.72 + .26 * half((j + 2.5) % 10), .78 - .55 * u[i]), [old[1]] * 13)


def make(content):
    path = glob.glob(os.path.join(content, PLACE, '*.bmd'))[0]; m = bmd.load(path); q = m.meshes[0]; bones = [q.v[0][0], q.v[1][0]]; rough = copy.deepcopy(q); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); parts = []
    for g in pieces(q, P):
        ids = {i for f in g for i in f[0][:3]}
        if P[list(ids)][:, 2].max() > 60: continue           # the old tail
        x = copy.deepcopy(q); x.f = list(g); x.v, x.n, x.t = list(q.v), list(q.n), list(q.t); x.v = [(next(iter({q.v[i][0] for i in ids})), *v[1:]) for v in x.v]; carved(content, x, B, 2.3, 2, 5.2, scales, 0, PLACE, .5); parts.append(x)
    s = Skin(q, B[0]); tail(s, B, P, bones, None)
    for x in parts: v, n, t = len(q.v), len(q.n), len(q.t); q.v += x.v; q.n += x.n; q.t += x.t; q.f += [(tuple(i + v for i in f[0]), tuple(i + n for i in f[1]), tuple(i + t for i in f[2]), b'') for f in x.f]
    return m, os.path.basename(path)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; m, name = make(content); folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, name)); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
