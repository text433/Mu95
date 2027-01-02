"""golems.py <Content> <out Content>: the Stone Golem (monster/26-StoneGolem) out of real boulders.

It was made of twenty-sided balls with the picture of the stone pulled over them any way.  Now every ball is
a boulder with cut faces, blunt edges and hollows, of the same size, in the same place and on the same bone,
and the picture lies straight on every side in one scale.  The picture is the game's own.
"""
import glob, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from celms import Skin
unit = detail.unit


def hull(D):
    """The triangles between points on a ball, one point after another."""
    T = [(0, 1, 2), (0, 2, 3), (0, 3, 1), (1, 3, 2)]; mid = D[:4].mean(0); T = [t if np.cross(D[t[1]] - D[t[0]], D[t[2]] - D[t[0]]) @ (D[t[0]] - mid) > 0 else t[::-1] for t in T]
    for k in range(4, len(D)):
        t = np.array(T); seen = (np.cross(D[t[:, 1]] - D[t[:, 0]], D[t[:, 2]] - D[t[:, 0]]) * (D[k] - D[t[:, 0]])).sum(1) > 1e-12
        edges = {(x[i], x[(i + 1) % 3]) for x, y in zip(T, seen) if y for i in range(3)}; T = [x for x, y in zip(T, seen) if not y] + [(a, b, k) for a, b in edges if (b, a) not in edges]
    return np.array(T)


def reach(c, tri, D):
    """How far the old surface is from c in every direction D."""
    a, e, g = tri[:, 0] - c, tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]; out = np.zeros(len(D))
    for k, d in enumerate(D):
        h = np.cross(d, g); det = (e * h).sum(1); det = np.where(abs(det) < 1e-9, 1e-9, det); s = -a; u = (s * h).sum(1) / det; q = np.cross(s, e); v = (q @ d) / det; t = (g * q).sum(1) / det
        hit = t[(u > -.02) & (v > -.02) & (u + v < 1.02) & (t > 0)]; out[k] = hit.max() if len(hit) else np.nan
    return np.where(np.isnan(out), np.nanmedian(out), out)


def boulder(s, tri, rg, many, cuts, scale):
    c = (tri.reshape(-1, 3).min(0) + tri.reshape(-1, 3).max(0)) / 2; k = np.arange(many) + .5; h = np.arccos(1 - 2 * k / many); a = np.pi * (1 + 5 ** .5) * k + rg.uniform(0, 6)
    D = unit(np.c_[np.cos(a) * np.sin(h), np.sin(a) * np.sin(h), np.cos(h)] + rg.normal(0, .35 / many ** .5, (many, 3))); near = D @ D.T; r = reach(c, tri, D)
    w = np.exp((near - 1) * many * .22); round_ = (w * r).sum(1) / w.sum(1); r = .45 * r + .55 * round_; size = np.median(r)
    X = D * (r * (1.035 + rg.normal(0, .018, many)))[:, None]
    for _ in range(cuts):                                   # a flat face where a piece was broken off
        n = unit(rg.normal(0, 1, 3)); top = (X @ n).max(); deep = top * rg.uniform(.80, .92); over = X @ n - deep; X = X - np.where(over > 0, over * .94, 0)[:, None] * n
    for _ in range(max(2, cuts // 3)):                      # a crack
        n, at = unit(rg.normal(0, 1, 3)), rg.uniform(-.35, .35) * size; X = X * (1 - .055 * np.exp(-((X @ n - at) / (size * .09)) ** 2))[:, None]
    F = hull(D); F = np.array([f if np.cross(X[f[1]] - X[f[0]], X[f[2]] - X[f[0]]) @ X[f].mean(0) > 0 else f[::-1] for f in F]); N = np.cross(X[F[:, 1]] - X[F[:, 0]], X[F[:, 2]] - X[F[:, 0]]); U = unit(N)
    group = list(range(len(F)))
    def root(i):
        while group[i] != i: i = group[i]
        return i
    side = {}
    for i, f in enumerate(F):
        for j in range(3): e = tuple(sorted((f[j], f[(j + 1) % 3]))); side.setdefault(e, []).append(i)
    for i, j in (x for x in side.values() if len(x) == 2):
        if U[i] @ U[j] > .965: group[root(i)] = root(j)
    g = [root(i) for i in range(len(F))]; soft = np.zeros_like(X); own = {}
    for i, f in enumerate(F):
        for v in f: soft[v] += N[i]; own[v, g[i]] = own.get((v, g[i]), 0) + N[i]
    soft = unit(soft); mean = {}; [mean.__setitem__(g[i], mean.get(g[i], 0) + N[i]) for i in range(len(F))]; shift = np.array([rg.uniform(.15, .5), rg.uniform(-.2, .2)]); known = {}      # the bare stone of the picture lies in the middle, moss round it
    for i, f in enumerate(F):
        ax = int(np.argmax(abs(mean[g[i]]))); k = []
        for v in f:
            if (v, g[i]) not in known: p = X[v]; t = [(p[1], p[2]), (p[0], p[2]), (p[0], p[1])][ax]; known[v, g[i]] = s.point(c + p, unit(own[v, g[i]]) * .7 + soft[v] * .3, (t[0] / scale + shift[0], .5 - t[1] / scale + shift[1]))
            k.append(known[v, g[i]])
        s.face(*k)


def make(content):
    path = glob.glob(os.path.join(content, 'monster', '26-StoneGolem', '*.bmd'))[0]; m = bmd.load(path); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); todo = []
    for f in pieces(q, P): ids = [list(x[0][:3]) for x in f]; todo.append((P[np.array(ids)], q.v[ids[0][0]][0]))
    s = Skin(q, B[0])
    for n, (tri, bone) in enumerate(todo): s.bone, s.R, s.o = bone, B[bone][:3, :3], B[bone][:3, 3]; big = len(tri) > 40; boulder(s, tri, np.random.default_rng(40 + n), 190 if big else 84, 16 if big else 9, 95.)
    return m, os.path.basename(path)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; m, name = make(content); folder = os.path.join(out, 'monster', '26-StoneGolem'); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, name)); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
