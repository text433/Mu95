"""ugunskurs.py <Content> <out Content>: the bonfire of Lorencia (Bonfire01): round logs with bark, a knot and a split end, charred into scales where they burn.

They were six square beams.  Each log lies where its beam lay, as thick and as long, and the glow lies round it like a skin.  The pictures are the old ones.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, apali
from ozols import find
PLACE = os.path.join('map', '00-Lorencia', 'objects'); unit = detail.unit; SIDES, ROWS = 14, 20


def beam(q, P, fs):
    """(cold end, hot end, half width, bone) of a beam; the picture is dark, or glows, at the hot end: v is small there."""
    ids = sorted({i for f in fs for i in f[0]}); X = np.unique(P[ids].round(1), axis=0); c = X.mean(0); d = np.linalg.svd(X - c)[2][0]; h = (X - c) @ d; d = d if d[2] > 0 else -d; h = (X - c) @ d; r = np.linalg.norm((X - c) - np.outer(h, d), axis=1).mean(); return c + d * h.min(), c + d * h.max(), r * .92, q.v[ids[0]][0]


def log(a, b, r, rg):
    """Points and normals of a log, rows from the cold to the hot end."""
    d = unit(b - a); x = unit(np.cross(d, (0, 0, 1))); y = np.cross(d, x); w = np.arange(SIDES) * 2 * np.pi / SIDES; t = np.linspace(0, 1, ROWS); p1, p2, p3 = rg.uniform(0, 6.28, 3); knot, turn = rg.uniform(.2, .45), rg.uniform(0, 6.28); bend = (x * rg.normal(0, 1) + y * rg.normal(0, 1)) * r * .16; G = np.zeros((ROWS, SIDES, 3))
    for i, s in enumerate(t):
        hot = np.clip((s - .5) / .3, 0, 1); bark = .055 * np.cos(6 * w + p1 + 1.5 * np.sin(5 * s + p2)) + .05 * np.cos(9 * w + p2 - 2 * s * 3); scale = -.10 * ((i % 3) == 0) - .07 * ((np.arange(SIDES) + (i // 3) % 2) % 3 == 0); k = .30 * np.exp(-((s - knot) / .05) ** 2 - (1 - np.cos(w - turn)) / .12)
        rad = r * (1.0 - .12 * s - .22 * hot * max(s - .8, 0) / .2 + bark * (1 - hot) + scale * hot + k + .03 * np.sin(s * 17 + p3)); G[i] = a + (b - a) * s + bend * np.sin(np.pi * s) + (np.cos(w)[:, None] * x + np.sin(w)[:, None] * y) * rad[:, None]
    return G, d


def skin(out, G, d, B, bone, uv, ends, lift=0., fade=.22):
    """Puts a log into the mesh lists; uv(angle share, length share)."""
    V, N, T, F = out; R, o = B[bone][:3, :3], B[bone][:3, 3]; g = np.concatenate([G, G[:, :1]], 1); along = np.gradient(G, axis=0); round_ = (np.roll(G, -1, 1) - np.roll(G, 1, 1)); n = unit(np.cross(round_, along)); mid = G.mean(1, keepdims=True); n = n * np.sign(((G - mid) * n).sum(-1, keepdims=True).mean() + 1e-9); n = np.concatenate([n, n[:, :1]], 1); s = len(V)
    def put(p, m, t): V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ m), 0, 0)); T.append((float(t[0]), float(t[1]))); return len(V) - 1
    def face(a, b, c, way):
        P = [R @ np.array(V[i][2:5]) + o for i in (a, b, c)]; F.append(((a, b, c) if np.cross(P[1] - P[0], P[2] - P[0]) @ way > 0 else (a, c, b),) * 3 + (b'',))
    for i in range(ROWS):
        for j in range(SIDES + 1): put(g[i, j] + n[i, j] * lift, n[i, j], uv(j / SIDES, i / (ROWS - 1)))
    for i in range(ROWS - 1):
        for j in range(SIDES): k = s + i * (SIDES + 1) + j; w = n[i, j] + n[i + 1, j + 1]; face(k, k + 1, k + SIDES + 2, w); face(k, k + SIDES + 2, k + SIDES + 1, w)
    for i, way, v in ((0, -d, ends[0]), (ROWS - 1, d, ends[1])):                   # the sawn end: three rings, the burnt one is hollow
        c = G[i].mean(0); last = [put(p + n[i, j] * lift, way, uv(j / SIDES, v)) for j, p in enumerate(g[i])]
        for share, deep in ((.62, .10), (.30, -.05)):
            ring = [put(c + (p - c) * share + way * deep * np.linalg.norm(p - c), way, uv(j / SIDES * share, abs(v - (1 - share) * fade))) for j, p in enumerate(g[i])]
            for j in range(SIDES): face(last[j], last[j + 1], ring[j + 1], way); face(last[j], ring[j + 1], ring[j], way)
            last = ring
        m = put(c, way, uv(.3, abs(v - fade)))
        for j in range(SIDES): face(last[j], last[j + 1], m, way)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); m = bmd.load(find(os.path.join(content, PLACE), 'Bonfire01.bmd')); B = [np.array(b) for b in detail.pose(m)]; wood, glow = m.meshes; rg = np.random.default_rng(6); logs = []
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in wood.v]); A, E = ([], [], [], []), ([], [], [], [])
    for fs in apali.pieces(wood, P):
        a, b, r, bone = beam(wood, P, fs); print(a.round(), b.round(), round(r, 1)); G, d = log(a, b, r, rg); skin(A, G, d, B, bone, lambda u, t: (2 * u % 2, .96 - .92 * t), (0., 1.)); skin(E, G, d, B, bone, lambda u, t: (.05 + 1.8 * abs(u - .5), .97 - .95 * t), (0., 1.), .5, .04)
    for q, L in ((wood, A), (glow, E)): q.v, q.n, q.t, q.f = L
    bmd.save(m, os.path.join(folder, 'Bonfire01.bmd')); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
