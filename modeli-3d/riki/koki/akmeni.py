"""akmeni.py <Content> <out Content>: the rocks of Noria (Object32, Object33, Object34), the ice cliffs of Devias (Object05, Object12) and its
rocks under snow (Object06, Object07, Object10, Object11, Object69, Object70, Object71, Object74), and the rocks of Tarkan (Object24, Object28, Object40, Object81).

They were balls of a few dozen triangles.  Now every rock is broken: flat faces with worn edges, ledges that follow the dark cracks of its own
picture and small chips.  The place, size and picture stay, and the bottom does not move.  A cliff is an open sheet: it breaks into slabs that stand
out by different amounts, and its borders stay where they were, so the pieces still meet.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find
from karogs import blur
unit = detail.unit


def gauss(r): x = np.arange(-int(3 * r), int(3 * r) + 1); g = np.exp(-(x / r) ** 2 / 2); return g / g.sum()


NORIA, DEVIAS, TARKAN = (os.path.join('map', k, 'objects') for k in ('03-Noria', '02-Devias', '08-Tarkan'))
#        map, times cut in four, flat faces, how deep they cut, depth of the cracks; a cliff: number of slabs, how far they stand out
ROCKS = [(NORIA, 'Object32', 2, 22, (.84, .96), 6.5), (NORIA, 'Object33', 2, 26, (.82, .96), 6.5), (NORIA, 'Object34', 2, 14, (.84, .96), 2.6),
         (DEVIAS, 'Object69', 2, 20, (.84, .97), 5.0), (DEVIAS, 'Object70', 2, 20, (.84, .97), 5.0), (DEVIAS, 'Object71', 2, 20, (.84, .97), 5.0),
         (DEVIAS, 'Object07', 2, 16, (.84, .97), 2.2), (DEVIAS, 'Object11', 2, 16, (.84, .97), 2.2), (DEVIAS, 'Object74', 2, 14, (.84, .97), 2.2), (DEVIAS, 'Object06', 2, 16, (.84, .97), 2.2), (DEVIAS, 'Object10', 2, 16, (.84, .97), 2.2),
         (DEVIAS, 'Object05', 2, 46, 34., 12.), (DEVIAS, 'Object12', 2, 46, 34., 12.),
         (TARKAN, 'Object28', 3, 30, (.78, .95), 5.), (TARKAN, 'Object24', 3, 30, (.78, .95), 5.), (TARKAN, 'Object40', 3, 30, (.78, .95), 5.), (TARKAN, 'Object81', 3, 30, (.78, .95), 5.)]


def make(content, place, name, times, count, deep, crack):
    rg = np.random.default_rng(int(name[-2:])); m = bmd.load(find(os.path.join(content, place), name + '.bmd')); q = m.meshes[0]; bone = q.v[0][0]; M = np.array(detail.pose(m)[bone]); R, o = M[:3, :3], M[:3, 3]; raw = np.array([R @ v[2:5] + o for v in q.v])
    P = [tuple(p) for p in raw]; same = {}; idx = [same.setdefault(tuple(np.round(p, 1)), i) for i, p in enumerate(P)]; faces = [([idx[v] for v in f[0]], [q.t[t] for t in f[2]]) for f in q.f]; out_way = [R @ sum(np.array(q.n[i][2:5]) for i in f[1]) for f in q.f]; cliff = not isinstance(deep, tuple); P = [np.array(p) for p in P]; c = np.mean([P[i] for i in sorted(set(idx))], 0)
    nrm = np.zeros((len(P), 3))
    for (v, _), way in zip(faces, out_way):                  # the stored normals say where the front is
        n = np.cross(P[v[1]] - P[v[0]], P[v[2]] - P[v[0]]); n = n if n @ (way if cliff or name in ('Object69', 'Object70') else sum(P[i] for i in v) / 3 - c) > 0 else -n; nrm[v] += n
    nrm = [unit(n + 1e-9) for n in nrm]; size = np.ptp(raw, 0)
    for _ in range(times):                                   # cut every triangle in four, the new points on a round surface
        half = {}; new = []
        def mid(a, b):
            k = (min(a, b), max(a, b))
            if k not in half:
                d = P[b] - P[a]; p = (P[a] + P[b]) / 2 + (nrm[b] @ d * nrm[b] - nrm[a] @ d * nrm[a]) / 8; P.append(p); nrm.append(unit(nrm[a] + nrm[b])); half[k] = len(P) - 1
            return half[k]
        for v, t in faces:
            a, b, d = v; x, y, z = mid(a, b), mid(b, d), mid(d, a); t = [np.array(i, float) for i in t]; u, w, s = (t[0] + t[1]) / 2, (t[1] + t[2]) / 2, (t[2] + t[0]) / 2
            new += [([a, x, z], [t[0], u, s]), ([x, b, y], [u, t[1], w]), ([z, y, d], [s, w, t[2]]), ([x, y, z], [u, w, s])]
        faces = new
    P, N = np.array(P), np.array(nrm); foot = P[:, 2].min() + .10 * size[2]; low = np.clip((P[:, 2] - foot) / (.15 * size[2]), 0, 1); Q = P.copy()
    img = mufiles.read(find(os.path.join(content, place), q.file.rsplit('.', 1)[0] + '.OZJ')).convert('L'); L = blur(np.asarray(img, float), gauss(1.6)); L = (L - L.mean()) / L.std(); dark, hits = np.zeros(len(P)), np.zeros(len(P))
    for v, t in faces:
        for i, (a, b) in zip(v, t): dark[i] += L[int(b * L.shape[0]) % L.shape[0], int(a * L.shape[1]) % L.shape[1]]; hits[i] += 1
    dark /= np.maximum(hits, 1)
    if not cliff:
        for k in range(count):                                   # the broken faces
            n = rg.normal(size=3) * [1, 1, .75]; n = unit(n / size); n[2] = abs(n[2]) if rg.random() < .75 else n[2]; h = (Q - c) @ n; d = h.max() * rg.uniform(*deep); Q -= np.outer(np.maximum(h - d, 0) * .93, n)
    else:                                                    # a cliff: slabs, each leaning its own way
        rim = {}
        for v, _ in faces:
            for i in range(3): e = tuple(sorted((v[i], v[(i + 1) % 3]))); rim[e] = rim.get(e, 0) + 1
        edge = np.array([P[i] for e, k in rim.items() if k == 1 for i in e]); free = np.clip(np.array([np.linalg.norm(edge - p, axis=1).min() for p in P]) / 70, 0, 1); seeds = P[rg.choice(len(P), count, replace=False)]; lean = rg.normal(0, .2, (count, 3)) * [1, 1, .6]; out_ = rg.uniform(-.35, 1., count) * deep; far = np.array([np.linalg.norm((P - s) * [1, 1, .55], axis=1) for s in seeds]) + 9 * np.sin(P @ rg.normal(0, .03, 3))[None]
        near = np.argsort(far, axis=0)[:2]; of = lambda k: out_[k] + np.einsum('ij,ij->i', P - seeds[k], lean[k]); d0, d1 = (far[near[i], np.arange(len(P))] for i in (0, 1)); mix = np.clip(.5 + (d1 - d0) / 60, .5, 1); step = of(near[0]) * mix + of(near[1]) * (1 - mix); Q += N * (np.clip(step, -.5 * deep, 1.3 * deep) * free)[:, None]; crack = crack * free; low = np.ones(len(P))
    f = 2 * np.pi / (size.min() * .55); wave = sum(np.sin(Q @ unit(rg.normal(size=3)) * f * s + rg.uniform(0, 6.28)) / s for s in (1, 1.7, 2.6)) / 2; Q += N * (np.clip(dark, -1.6, 1.0) * .55 * crack + wave * .25 * crack)[:, None]
    lo, hi, a, b = Q.min(0), Q.max(0), P.min(0), P.max(0)
    if not cliff: Q = (Q - lo) / (hi - lo) * (b - a) + a; Q[:, 2] = P[:, 2] + (Q[:, 2] - P[:, 2]) * low   # as large as before, on the same foot
    fn = np.zeros((len(faces), 3)); out = [[] for _ in Q]
    for i, (v, _) in enumerate(faces):
        n = np.cross(Q[v[1]] - Q[v[0]], Q[v[2]] - Q[v[0]]); n = n if n @ sum(N[j] for j in v) > 0 else -n; fn[i] = n; [out[j].append(i) for j in v]
    un = fn / np.maximum(np.linalg.norm(fn, axis=1), 1e-9)[:, None]; q.v, q.n, q.t, q.f = [], [], [], []; known = {}
    for i, (v, t) in enumerate(faces):
        if np.linalg.norm(fn[i]) < 1e-3: continue
        ids = []
        for j, uv in zip(v, t):                              # edges sharper than 32 degrees stay edges
            near = [k for k in out[j] if un[k] @ un[i] > .85]; n = unit(fn[near].sum(0)); key = (j, *np.round(n, 2), *np.round(uv, 3))
            if key not in known: q.v.append((bone, 0, *(R.T @ (Q[j] - o)))); q.n.append((bone, 0, *(R.T @ n), 0, 0)); q.t.append((float(uv[0]), float(uv[1]))); known[key] = len(q.v) - 1
            ids.append(known[key])
        a, b, d = (Q[j] for j in v); ids = ids if np.cross(b - a, d - a) @ un[i] > 0 else ids[::-1]; q.f.append((tuple(ids),) * 3 + (b'',))
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for place, name, *how in ROCKS:
        if sys.argv[3:] and name not in sys.argv[3:]: continue
        os.makedirs(os.path.join(out, place), exist_ok=True); m = make(content, place, name, *how); bmd.save(m, os.path.join(out, place, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
