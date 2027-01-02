"""dzeltenkoks.py <Content> <out Content>: the tree with yellow leaves in Tarkan (Object34).

Made as the oaks in ozols.py: every sheet of leaves stays at its place and in its colours, but it is drawn leaf by leaf in the colours of autumn, it is bent
smoothly, and small sprigs stand out of it.  A bough carries every sheet, the trunk is round with furrowed bark, and the bare branches fork into twigs.
New picture: ownyellow.ozt.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, krasaini, mufiles, ozols
from apali import pieces
from celms import Skin
from kugis import weld
from laudis import space
from muskuli import swell
from ozols import find, rg
from tuksnesis import PLACE, relief
unit = detail.unit
SPRIGS = 13


def crown(q, B, trunk, axis):
    P = space(q, B); V, N, T, F = [], [], [], []; R, o = B[0][:3, :3], B[0][:3, 3]; wood = Skin.__new__(Skin); wood.q = trunk; wood.bone = 0; wood.R, wood.o = R, o
    def put(points, uvs, normals, a, b):
        base = len(V)
        for p, t, n in zip(points, uvs, normals): V.append((0, 0, *(R.T @ (p - o)))); N.append((0, 0, *(R.T @ unit(n)), 0, 0)); T.append((float(t[0]), float(t[1])))
        for j in range(a - 1):
            for i in range(b - 1):
                k = base + j * b + i
                for t in ((k, k + 1, k + b + 1), (k, k + b + 1, k + b)):
                    x, y, z = (np.array(points[w - base]) for w in t); front = np.cross(y - x, z - x) @ sum(normals[w - base] for w in t) > 0; F.append((t if front else t[::-1],) * 3 + (b'',))
    bend = lambda t: np.array([2 * (t - .5) * (t - 1), 4 * t * (1 - t), 2 * t * (t - .5)])      # through the three points of a side
    for g in pieces(q, P):
        C, D = np.zeros((3, 3, 3)), np.zeros((3, 3, 3))
        for f in g:
            for i, n, t in zip(*f[:3]): u, v = (int(round(2 * x)) for x in q.t[t][:2]); C[v, u] = P[i]; D[v, u] = R @ np.array(q.n[n][2:5])
        at = lambda u, v, K=C: np.einsum('i,j,ijk->k', bend(v), bend(u), K); far = {s: np.linalg.norm(at(*s)[:2] - axis(at(*s)[2])[:2]) for s in ((.5, 0), (.5, 1), (0, .5), (1, .5))}; root = min(far, key=far.get); tip = (1 - root[0], 1 - root[1]); wide = np.linalg.norm(C[0, 2] - C[0, 0]); high = np.linalg.norm(C[2, 0] - C[0, 0])
        S = np.linspace(-.05, 1.05, 5); pts = [at(u, v) for v in S for u in S]; put(pts, [(min(max(u, .002), .998) / 2, min(max(v, .002), .998)) for v in S for u in S], [at(u, v, D) for v in S for u in S], 5, 5)
        line = [at(root[0] + (tip[0] - root[0]) * k, root[1] + (tip[1] - root[1]) * k) for k in (0, .3, .6, .85)]; inner = axis(line[0][2] - 6); line = [inner] + [p - [0, 0, 1.6] for p in line]; u = rg.random(); wood.limb(line, [2.6, 2.2, 1.6, 1., .25], 4, (u, u + .5), (.76, .98))
        for s in range(SPRIGS):
            k = rg.integers(4); u, v = rg.uniform(.15, .85, 2); n = unit(at(u, v, D)); p = at(u, v) + n * rg.uniform(-3, 5); out = unit(at(*tip) - at(*root)); x = unit(np.cross(out, n) + rg.normal(0, .35, 3)); y = unit(out + n * rg.uniform(-.9, .9) + rg.normal(0, .3, 3)); r = .135 * (wide + high) / 2 * rg.uniform(.9, 1.35); u0, v0 = .5 + .25 * (k % 2), .5 * (k // 2)
            put([p + (-x - y) * r, p + (x - y) * r, p + (-x + y) * r, p + (x + y) * r], [(u0, v0), (u0 + .25, v0), (u0, v0 + .5), (u0 + .25, v0 + .5)], [n + .3 * (a * x + b * y) for a, b in ((-1, -1), (1, -1), (-1, 1), (1, 1))], 2, 2)
    q.v, q.n, q.t, q.f, q.file = V, N, T, F, 'ownyellow.tga'


if __name__ == '__main__':
    content, out = sys.argv[1:3]; source = os.path.join(content, PLACE); folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    m = bmd.load(find(source, 'Object34.bmd')); B = [np.array(b) for b in detail.pose(m)]; leaf, trunk = m.meshes
    old = [space(trunk, B), [v[0] for v in trunk.v], [f[0][:3] for f in trunk.f]]; body = max(pieces(trunk, old[0]), key=lambda g: np.ptp(old[0][sorted({i for f in g for i in f[0]})][:, 2])); ids = sorted({i for f in body for i in f[0]}); Q = old[0][ids]; levels = np.unique(np.round(Q[:, 2] / 12)) * 12; mid = np.array([[*Q[abs(Q[:, 2] - z) < 14][:, :2].mean(0), z] for z in levels if (abs(Q[:, 2] - z) < 14).any()])
    axis = lambda z: np.array([np.interp(z, mid[:, 2], mid[:, 0]), np.interp(z, mid[:, 2], mid[:, 1]), z])
    detail.SHARP, detail.RIDGE = np.cos(np.radians([78, 110])); detail.ROUND, detail.BOX = np.radians([100, 130]); detail.BULGE = .2; detail.ROUNDS = 2
    mesh = detail.Mesh(trunk, B, 700.); mesh.refine(); mesh.store(); swell(trunk, B, relief(mufiles.read(find(source, 'test2.OZJ')), 1.6, 9., 18.), {None: 2.6}, 12., 3, (), .3, tile=True); weld(trunk); print('twigs', krasaini.twigs(m, B, old))
    crown(leaf, B, trunk, axis); bmd.save(m, os.path.join(folder, 'Object34.bmd')); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
    a = ozols.leaf_picture(source, 'test2.OZT', vary=.9, size=.068, draw=krasaini.autumn, count=950); w = np.maximum(a[..., 3:], 2.); half = lambda v: (v[::2, ::2] + v[1::2, ::2] + v[::2, 1::2] + v[1::2, 1::2]) / 4; a = np.concatenate([half(a[..., :3] * w) / half(w), half(a[..., 3:])], 2)
    mufiles.write(Image.fromarray(a.round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownyellow.ozt'))
