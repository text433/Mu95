"""dzelksni.py <Content> <out Content>: the spikes that shoot out of the floor of the Dungeon (Object41): round, with a collar, furrows and a nicked edge.

They were three-sided needles.  Each spike stays on its own bone, as long and as wide as before, and takes its colours from the same strip of the picture.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, apali
from ozols import find
PLACE = os.path.join('map', '01-Dungeon', 'objects')


def spikes(m, q, rg, sides=14):
    B = np.array(detail.pose(m)); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); V, N, T, F = [], [], [], []
    for fs in apali.pieces(q, P):
        ids = sorted({i for f in fs for i in f[0]}); bone = q.v[ids[0]][0]; R, o = B[bone][:3, :3], B[bone][:3, 3]; top = max(ids, key=lambda i: P[i][2]); low = np.unique(np.round([P[i] for i in ids if P[i][2] < P[top][2] - 20], 1), axis=0); c = low.mean(0); r0 = np.linalg.norm(low - c, axis=1).mean(); tip = P[top]
        tv = {tuple(np.round(P[i], 1)): np.array(q.t[t]) for f in fs for i, t in zip(f[0], f[2])}; end = tv[tuple(np.round(tip, 1))]; turn = np.arctan2(*(low - c).T[1::-1]); o3 = np.argsort(turn); turn, foot = turn[o3], np.array([tv[tuple(np.round(low[k], 1))] for k in o3])
        def at(a): return np.array([np.interp(a, np.r_[turn, turn + 2 * np.pi, turn + 4 * np.pi], np.tile(foot[:, j], 3)) for j in (0, 1)])
        h = np.r_[0, .04, .05, .11, .12, np.linspace(.16, .93, 15), .975, 1.]; ph = rg.uniform(0, 7); base = len(V); wave = rg.uniform(0, 7)
        for k, t in enumerate(h):
            for s in range(sides + 1):
                a = 2 * np.pi * s / sides; d = np.array([np.cos(a), np.sin(a), 0]); r = r0 * .84 * (1 - t) ** .86 * (1 + .07 * np.cos(4 * a + ph + 5 * t) + (.03 * np.sin(t * 41 + wave) if .16 < t < .93 else 0)) + (r0 * .30 if t in (.05, .11) else 0); p = c + (tip - c) * t + d * max(r, .02)
                V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ detail.unit(d - np.array([0, 0, .08]))), 0, 0)); T.append(tuple(at(turn[0] + 1e-6 + (a - turn[0]) % (2 * np.pi) if s < sides else turn[0] + 1e-6 + (-turn[0]) % (2 * np.pi)) * (1 - t) + end * t))
        for k in range(len(h) - 1):
            for s in range(sides): a = base + k * (sides + 1) + s; b = a + sides + 1; F += [((a, a + 1, b + 1),) * 3 + (b'',), ((a, b + 1, b),) * 3 + (b'',)]
    q.v, q.n, q.t, q.f = V, N, T, F


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); m = bmd.load(find(os.path.join(content, PLACE), 'Object41.bmd')); rg = np.random.default_rng(2)
    for q in m.meshes:
        if q.file.startswith('wire'): spikes(m, q, rg)
    bmd.save(m, os.path.join(folder, 'Object41.bmd')); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
