"""laukakmeni.py <Content> <out Content> [name...]: the boulders of Lorencia (Stone01 to Stone05) and the small ones of Noria (Object34) with broken faces,
edges, ledges and cracks.

They were smooth potatoes.  Every boulder is cut by a few dozen planes a little inside its old outline, the way rock breaks, and then weathered: small
ledges along one direction, a crack or two, fine unevenness.  Nothing grows past the old outline, and every point keeps its place in the old picture.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, apali
from ozols import find
unit = detail.unit; LORENCIA, NORIA = (os.path.join('map', k, 'objects') for k in ('00-Lorencia', '03-Noria'))
# folder, the longest edge, how much deeper it is broken, the picture of the rock
STONES = {'Stone01': (LORENCIA, 20., 0., 'ston01'), 'Stone02': (LORENCIA, 20., 0., 'ston01'), 'Stone03': (LORENCIA, 17., 0., 'ston01'), 'Stone04': (LORENCIA, 7., .08, 'ston01'), 'Stone05': (LORENCIA, 7., .08, 'ston01'),
          'Object34': (NORIA, 9., .06, 'ston001')}


def finer(tri, limit):
    """tri: n x 3 x 5 (place and picture); cuts the long edges, neighbours alike."""
    for _ in range(6):
        L = np.linalg.norm(tri[:, [1, 2, 0], :3] - tri[:, :, :3], axis=2); cut = L > limit
        if not cut.any(): break
        out = []
        for t, c in zip(tri, cut):
            m = (t + t[[1, 2, 0]]) / 2; k = c.sum()
            if k == 0: out.append(t)
            elif k == 3: out += [np.array(x) for x in ((t[0], m[0], m[2]), (m[0], t[1], m[1]), (m[2], m[1], t[2]), (m[0], m[1], m[2]))]
            elif k == 1: i = int(np.argmax(c)); a, b, e = t[i], t[(i + 1) % 3], t[i - 1]; out += [np.array((a, m[i], e)), np.array((m[i], b, e))]
            else:
                i = int(np.argmin(c)); a, b, e = t[i], t[(i + 1) % 3], t[i - 1]; x, y = m[(i + 1) % 3], m[i - 1]; out += [np.array((y, x, e)), np.array((a, b, x)), np.array((a, x, y))]
        tri = np.array(out)
    return tri


def broken(X, rg, deep=0.):
    """Points of one boulder after the breaking."""
    lo, hi = X.min(0), X.max(0); c = (lo + hi) / 2; half = (hi - lo) / 2; size = half.mean(); Y = (X - c); n = 34; d = unit(rg.normal(0, 1, (n, 3)) * (1, 1, .8)); d = unit(d / (half / size)); reach = (Y @ d.T).max(0) * (np.r_[rg.uniform(.66, .84, 9), rg.uniform(.80, .95, n - 9)] - deep)
    with np.errstate(divide='ignore', invalid='ignore'): s = np.where(Y @ d.T > 1e-6, reach / (Y @ d.T), 9.)
    k = 70.; s = -np.log(np.exp(-k * s).sum(1) + np.exp(-k)) / k; Y = Y * np.clip(s, .5, 1.)[:, None]                 # the nearest plane wins, its edges a little worn
    ledge = unit(np.array([rg.normal(0, .5), rg.normal(0, .5), 1.])); h = Y @ ledge / size * rg.uniform(3.2, 4.4) + .35 * np.sin(Y @ unit(rg.normal(0, 1, 3)) / size * 3); saw = h - np.floor(h); Y = Y * (1 - .050 * np.clip(saw - .15, 0, 1) ** 1.5 * (saw < .97))[:, None]
    for _ in range(2): w = unit(rg.normal(0, 1, 3)); a = Y @ w / size - rg.uniform(-.35, .35) + .09 * np.sin(Y @ unit(rg.normal(0, 1, 3)) / size * 7); Y = Y * (1 - .085 * np.exp(-(a / .045) ** 2))[:, None]
    for f, g in ((9., .012), (19., .007)): w = rg.normal(0, 1, (4, 3)); Y = Y * (1 + g * np.sin(Y @ w.T / size * f / 2 + rg.uniform(0, 6, 4)).mean(1) * 2)[:, None]
    Y[:, 2] = np.where(X[:, 2] < c[2], X[:, 2] - c[2], Y[:, 2]); return c + Y          # below its middle a boulder stays as deep in the ground as it was


def put(q, B, tri, bone, crease=.80):
    """Triangles into the mesh; an edge sharper than `crease` stays an edge."""
    P = tri[:, :, :3]; key = {}; ids = np.array([[key.setdefault(tuple(np.round(p, 1)), len(key)) for p in t] for t in P]); F = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); U = unit(F + 1e-12); near = [[] for _ in key]; [near[i].append(k) for k, t in enumerate(ids) for i in t]; R, o = B[bone][:3, :3], B[bone][:3, 3]; seen = {}; V, N, T, f = q.v, q.n, q.t, q.f
    for k, t in enumerate(tri):
        r = []
        for i, x in zip(ids[k], t):
            l = [j for j in near[i] if U[j] @ U[k] > crease]; n = unit(F[l].sum(0) + 1e-12); z = (i, *np.round(n, 1), *np.round(x[3:], 3))
            if z not in seen: seen[z] = (len(V), len(N), len(T)); V.append((bone, 0, *(R.T @ (x[:3] - o)))); N.append((bone, 0, *(R.T @ n), 0, 0)); T.append((float(x[3]), float(x[4])))
            r.append(seen[z])
        f.append((*zip(*r), b''))


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for name in sys.argv[3:] or STONES:
        place, limit, deep, rock = STONES[name]; folder = os.path.join(out, place); os.makedirs(folder, exist_ok=True); m = bmd.load(find(os.path.join(content, place), name + '.bmd')); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]
        for q in m.meshes:
            if not q.file.lower().startswith(rock): continue
            P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); moved = []; parts = apali.pieces(q, P); old, q.v, q.n, q.t, q.f = (q.v, q.t), [], [], [], []
            for j, fs in enumerate(parts):
                tri = np.array([[[*P[i], *old[1][t][:2]] for i, t in zip(f[0], f[2])] for f in fs]); size = np.ptp(tri[:, :, :3].reshape(-1, 3), axis=0).max(); tri = finer(tri, max(limit * (min(1, (size / 200) ** .5) if limit > 9 else 1), 5.)); flat = tri[:, :, :3].reshape(-1, 3).copy()
                if size > 12: tri[:, :, :3] = broken(flat, np.random.default_rng(j + 10 * int(name[-1])), deep).reshape(-1, 3, 3); moved.append((flat.copy(), tri[:, :, :3].reshape(-1, 3)))
                put(q, B, tri, old[0][fs[0][0][0]][0])
        for q in m.meshes:                                       # the tufts of grass go along with the stone that they grow on
            if q.file.lower().startswith(rock): continue
            P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); a, b = (np.concatenate(x) for x in zip(*moved)); q.v = list(q.v)
            for fs in apali.pieces(q, P):
                ids = sorted({i for f in fs for i in f[0]}); foot = P[ids][np.argsort(P[ids][:, 2])[:2]].mean(0); k = np.linalg.norm(a - foot, axis=1).argmin(); d = b[k] - a[k]
                for i in ids: R = B[q.v[i][0]][:3, :3]; q.v[i] = (*q.v[i][:2], *(np.array(q.v[i][2:5]) + R.T @ d))
        bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
