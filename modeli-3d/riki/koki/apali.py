"""apali.py <Content> <out Content> [map or map/model ...]: what was meant to be round is round: barrels, pots, bottles, candles, basins, wells, lamps.

The old models have five to twelve corners where a turned thing has none.  Every loose piece of a mesh whose points lie on circles round one axis
is found by itself; each of its triangles is cut finer, and the new points go on the circles and on a smooth outline between them.  Each keeps its
own place in the old picture, so the colours, the hoops and the labels stay exactly where they were.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import find

unit = lambda v: v / (np.linalg.norm(v, axis=-1, keepdims=True) + 1e-12)
ROUND = {'00-Lorencia': 'Beer01 Beer02 Beer03 Candle01 Cannon01 Cannon02 Cannon03 Carriage01 Carriage02 Carriage03 Carriage04 Furniture01 Furniture02 Straw01 Straw02 StreetLight01 TreasureDrum01 Waterspout01 Well01 Well02 Well03 Well04',
         '01-Dungeon': 'Object09 Object28 Object29 Object35 Object37 Object43 Object52', '02-Devias': 'Object04 Object30 Object44 Object45 Object46 Object48 Object49 Object50 Object51 Object52 Object53 Object58 Object61 Object62 Object91 Object103',
         '03-Noria': 'Object09 Object19 Object22 Object36 Object40', '06-Arena': 'Object03 Object05 Object09 Object10 Object17 Object18 Object19 Object20 Object28 Object29 Object30 Object31'}
SQUARE = {'Candle01': 42.9}     # turned things that had only four corners, and the height at which a piece is cut in two
TINY, SIDES, LARGE = 15, 20, 40         # corners of a bottle, of a barrel and of something more than 1.5 steps wide


def pieces(q, P, cut=None):
    """The faces of a mesh, sorted into loose pieces."""
    at = {}; ids = [at.setdefault(tuple(np.round(p, 1)), len(at)) for p in P]; up = list(range(len(at)))
    def top(a):
        while up[a] != a: a = up[a]
        return a
    for f in q.f:
        a = [top(ids[i]) for i in f[0]]
        for b in a[1:]: up[top(b)] = top(a[0])
    out = {}
    for f in q.f: out.setdefault((top(ids[f[0][0]]), cut is not None and min(P[i][2] for i in f[0]) > cut), []).append(f)
    return list(out.values())


def clusters(x, gap):
    o = np.argsort(x); new = np.r_[0, np.cumsum(np.diff(np.asarray(x)[o]) > gap)]; out = np.empty(len(o), int); out[o] = new; return out


def regular(turn, least):
    """Corners all the way round and about evenly spread; a box with cut corners or a half table is not."""
    t = np.sort(turn % (2 * np.pi)); gap = np.diff(np.r_[t, t[:1] + 2 * np.pi]); gap = gap[gap > .05]; return len(gap) >= least and gap.max() < 6.9 / least and gap.min() > .45 * gap.max()


def axis_of(Q, ways, least=5):
    """The axis that the points Q lie round: (share of the points that do, centre, axis, x, y, node of each point, nodes as (height, radius))."""
    Q0 = Q; Q = np.unique(Q.round(2), axis=0); size = np.ptp(Q, axis=0).max(); best = None
    for d in list(ways) + list(np.linalg.svd(Q - Q.mean(0), full_matrices=False)[2]):
        d = unit(np.asarray(d, float)); x = unit(np.cross(d, (0, 0, 1) if abs(d[2]) < .9 else (1, 0, 0))); y = np.cross(d, x); h, p = Q @ d, np.c_[Q @ x, Q @ y]; g = clusters(h, size * .012); n = g.max() + 1
        big = np.bincount(g)[g] >= 4
        if big.sum() < 5: continue
        A = np.zeros((big.sum(), 2 + n)); A[:, :2] = 2 * p[big]; A[np.arange(big.sum()), 2 + g[big]] = 1; c = np.linalg.lstsq(A, (p[big] ** 2).sum(1), rcond=None)[0][:2]; r = np.linalg.norm(p - c, axis=1); R = r.max(); good, nodes = 0, {}
        for k in range(n):
            w = np.where(g == k)[0]; s = clusters(r[w], R * .05)
            for j in range(s.max() + 1):
                v = w[s == j]; nodes[k, j] = (h[v].mean(), r[v].mean() if r[v].mean() > R * (.05 if len(v) < 4 else .01) else 0.); good += len(v) if (len(v) >= 4 and np.ptp(r[v]) < R * .07) or nodes[k, j][1] == 0 else 0
        rings = regular(np.arctan2(*(p[r > R * .9] - c).T[::-1]), least); got = (good / len(Q) - .01 * (abs(d[2]) < .99), c[0] * x + c[1] * y, d, x, y, nodes)
        if rings and R > size * .03 and (best is None or got[0] > best[0] + .005): best = got
    if best is None: return None
    s, c, d, x, y, nodes = best; names = list(nodes); val = np.array([nodes[k] for k in names]); q = Q0 - c; h, r = Q0 @ d, np.linalg.norm(q - np.outer(q @ d, d), axis=1); return s, c, d, x, y, [int(np.argmin(np.abs(val[:, 0] - a) + np.abs(val[:, 1] - b))) for a, b in zip(h, r)], val


def rounded(q, faces, P, N, ring):
    """Replaces the faces of one piece; new points go to the lists of q."""
    _, c, d, x, y, node, val = ring; used = sorted({i for f in faces for i in f[0]}); node = dict(zip(used, node)); bone = q.v[used[0]][0]; T = np.array(q.t); turn = {i: np.arctan2((P[i] - c) @ y, (P[i] - c) @ x) for i in used}
    count = {}
    for i in used: count.setdefault(node[i], set()).add(round(turn[i], 2) % 6.28)
    corners = max(len(v) for v in count.values()); n = 5 if corners == 4 else int(np.clip(np.ceil((LARGE if val[:, 1].max() > 75 else SIDES if val[:, 1].max() > 12 else TINY) / corners), 2, 4)); val = val * (1, .88 if corners == 4 else 1); near = {}
    for f in faces:
        for a, b in zip(f[0], f[0][1:] + f[0][:1]):
            if node[a] != node[b]: near.setdefault(node[a], set()).add(node[b]); near.setdefault(node[b], set()).add(node[a])

    def slope(i, j):
        """The direction of the outline at ring i on the way to ring j: bent towards the ring before, if the corner there is soft."""
        way = val[j] - val[i]; L = np.linalg.norm(way); w = way / L; before = [k for k in near[i] if k != j]
        if len(before) == 1 and val[i][1] > 0:
            b = val[i] - val[before[0]]; short = np.linalg.norm(b); b = b / short
            if b @ w > (.72 if .3 < short / L < 3.3 else .95): w = unit(w + b)       # a short foot does not bend a long side
        return w * L

    def outline(i, j, t):
        a, b, s, e = val[i], val[j], slope(i, j), -slope(j, i); t2, t3 = t * t, t * t * t; p = (2 * t3 - 3 * t2 + 1) * a + (t3 - 2 * t2 + t) * s + (3 * t2 - 2 * t3) * b + (t3 - t2) * e
        return p, (6 * t2 - 6 * t) * a + (3 * t2 - 4 * t + 1) * s + (6 * t - 6 * t2) * b + (3 * t2 - 2 * t) * e

    def put(p, m, uv): q.v.append((bone, 0, *p)); q.n.append((bone, 0, *unit(m), 0, 0)); q.t.append((float(uv[0]), float(uv[1]))); return len(q.v) - 1
    def face(a, b, e, want): w = np.cross(np.subtract(q.v[b][2:5], q.v[a][2:5]), np.subtract(q.v[e][2:5], q.v[a][2:5])); k = (a, b, e) if w @ want > 0 else (a, e, b); np.linalg.norm(w) > 1e-4 and out.append((k, k, k, b''))
    out, caps = [], {}
    for f in faces:
        ks = [node[i] for i in f[0]]; flat = np.cross(P[f[0][1]] - P[f[0][0]], P[f[0][2]] - P[f[0][0]]); flat = flat if np.linalg.norm(flat) > 1e-6 else N[list(f[1])].sum(0)
        if len(set(ks)) == 1: caps.setdefault((ks[0], flat @ d > 0), []).append(f); continue
        kinds = sorted(set(ks))
        i, j = kinds; firm = [k for k in range(3) if val[ks[k]][1] > 0]; a0 = turn[f[0][firm[0]]]; ang = np.array([a0 + (turn[f[0][k]] - a0 + np.pi) % (2 * np.pi) - np.pi if k in firm else 0. for k in range(3)]); hold = np.array([k in firm for k in range(3)], float); grid = {}
        for u in range(n + 1):
            for v in range(n + 1 - u):
                w = np.array([n - u - v, u, v], float) / n; t = sum(w[k] for k in range(3) if ks[k] == j); (h, r), (dh, dr) = outline(i, j, t); s = (w * hold).sum(); a = (w * hold * ang).sum() / s if s > 1e-9 else (hold * ang).sum() / hold.sum(); out_ = np.cos(a) * x + np.sin(a) * y; m = dh * out_ - dr * d
                grid[u, v] = put(c + h * d + max(r, 0) * out_, m if m @ flat > 0 else -m, w @ T[list(f[2])])
        for u in range(n):
            for v in range(n - u):
                face(grid[u, v], grid[u + 1, v], grid[u, v + 1], flat)
                if u + v < n - 1: face(grid[u + 1, v], grid[u + 1, v + 1], grid[u, v + 1], flat)
    for (k, side), fs in caps.items():
        ids = sorted({i for f in fs for i in f[0]}); uv = {i: T[t] for f in fs for i, t in zip(f[0], f[2])}; A = np.c_[P[ids] @ x, P[ids] @ y, np.ones(len(ids))]; M = np.linalg.lstsq(A, np.array([uv[i] for i in ids]), rcond=None)[0]; h, r = val[k]; up = d if side else -d; a = sorted({round(turn[i] % (2 * np.pi), 4) for i in ids}); a = [b for b, e in zip(a, a[1:] + [a[0] + 7]) if e - b > .02]
        ring_ = [b + (e - b) * s / n for b, e in zip(a, a[1:] + [a[0] + 2 * np.pi]) for s in range(n)]; spot = lambda p: put(p, up, np.array([p @ x, p @ y, 1]) @ M); mid = spot(c + h * d); rim = [spot(c + h * d + r * (np.cos(b) * x + np.sin(b) * y)) for b in ring_]
        for b in range(len(rim)): face(mid, rim[b], rim[(b + 1) % len(rim)], up)
    return out


def make(content, name, tell=True, folder='00-Lorencia'):
    path = find(os.path.join(content, 'map', folder, 'objects'), name + '.bmd'); m, rest = bmd.load(path), bmd.load(path); B = np.array(detail.pose(m)); made = []
    for q, other in zip(m.meshes, rest.meshes):
        seen = {}; q.f = [(tuple(seen.setdefault(k, len(seen)) for k in zip(*f[:3])),) * 3 + (at,) for at, f in enumerate(q.f)]; q.v, q.n, q.t = ([src[k[z]] for k in seen] for z, src in enumerate((q.v, q.n, q.t)))
        P = np.array([v[2:5] for v in q.v]); W = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); N = np.array([v[2:5] for v in q.n]); new, left = [], []
        for faces in pieces(q, W, SQUARE.get(name)):
            used = sorted({i for f in faces for i in f[0]}); own = {q.v[i][0] for i in used}; got = None
            if len(own) == 1 and len(faces) >= 8 and all(len(f[0]) == 3 for f in faces): R = B[own.pop()][:3, :3]; got = axis_of(P[used], [R[2], R[1], R[0], (1, 0, 0), (0, 1, 0), (0, 0, 1)], 4 if name in SQUARE else 5)
            ok = got is not None and got[0] > .92
            if ok: at = dict(zip(used, got[5])); ok = all(len({at[i] for i in f[0]}) < 3 for f in faces)
            if tell: print(' ', name, q.file, len(faces), 'faces', 'round' if ok else 'left', None if got is None else round(float(got[0]), 2))
            if ok: new += rounded(q, faces, P, N, got)
            else: left += [f[3] for f in faces]
        q.f = new; tidy(q); made.append(q); other.f = [other.f[i] for i in sorted(left)]
    detail.refine(rest)         # what is not round gets the same finer shape as every other model
    for q, other in zip(made, rest.meshes):
        v, n, t = len(other.v), len(other.n), len(other.t); other.v, other.n, other.t = list(other.v) + q.v, list(other.n) + q.n, list(other.t) + q.t; other.f = list(other.f) + [(tuple(i + v for i in f[0]), tuple(i + n for i in f[0]), tuple(i + t for i in f[0]), b'') for f in q.f]
    return rest


def tidy(q):
    """Drops what no face uses any more."""
    used = sorted({i for f in q.f for i in f[0]}); at = {i: j for j, i in enumerate(used)}; q.v, q.n, q.t = ([src[i] for i in used] for src in (q.v, q.n, q.t)); q.f = [(tuple(at[i] for i in f[0]),) * 3 + (b'',) for f in q.f]


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for folder in sys.argv[3:] or ROUND:
        folder, _, one = folder.partition('/'); place = os.path.join(out, 'map', folder, 'objects'); os.makedirs(place, exist_ok=True)
        for name in [one] if one else ROUND[folder].split(): m = make(content, name, False, folder); bmd.save(m, os.path.join(place, name + '.bmd')); print(folder, name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
