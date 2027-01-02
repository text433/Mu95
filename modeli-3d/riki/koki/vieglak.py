#!/usr/bin/env python3
"""Fewer triangles, same look: vieglak.py <bmd...> [--far .08] [--turn .13] [--dots 2.5]

A point goes when the faces that stay pass within `far` of it, shade within `turn` of it (length of the
difference of the two normals) and show the same place of the picture within `dots` of its dots. Everything
that already went is asked again each time, so errors don't add up. Edges, outlines and picture seams stay.
"""
import heapq, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__)); sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd


def near(p, A, AB, AC):
    """For points p and triangles (A, A + AB, A + AC): the squared distance of each pair and the weights there."""
    d = p[:, None] - A; a, b, c = (AB * AB).sum(1), (AB * AC).sum(1), (AC * AC).sum(1); e, f = np.einsum('pnk,nk->pn', d, AB), np.einsum('pnk,nk->pn', d, AC); z = a * c - b * b + 1e-12
    v, w = (c * e - b * f) / z, (a * f - b * e) / z; out = (v < 0) | (w < 0) | (v + w > 1)
    s1, s2 = np.clip(e / (a + 1e-12), 0, 1), np.clip(f / (c + 1e-12), 0, 1); BC = AC - AB; s3 = np.clip(np.einsum('pnk,nk->pn', d - AB, BC) / ((BC * BC).sum(1) + 1e-12), 0, 1)
    V = np.stack([v, s1, 0 * s1, 1 - s3]); W = np.stack([w, 0 * s1, s2, s3]); r = d - V[..., None] * AB - W[..., None] * AC; r = (r * r).sum(3); r[0][out] = 1e9; k = r.argmin(0)[None]; return tuple(np.take_along_axis(x, k, 0)[0] for x in (r, V, W))


def lighten(q, size, far=.08, turn=.13, dots=2.5):
    """One part of a model; `size` is its picture's width and height in dots."""
    P = np.array([v[2:5] for v in q.v], float); N = np.array([n[2:5] for n in q.n], float); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9; T = np.array(q.t, float)
    spot = {}; of = [spot.setdefault((v[0], *np.round(v[2:5], 2)), len(spot)) for v in q.v]; bone = [q.v[0][0]] * len(spot); wedge = {}; C = []; pos = np.zeros((len(spot), 3))
    for v, s in zip(q.v, of): bone[s] = v[0]; pos[s] = v[2:5]
    faces = []
    for f in q.f:
        r = []
        for v, n, t in zip(*f[:3]):
            z = (of[v], *np.round(N[n], 2), *np.round(T[t], 4))
            if z not in wedge: wedge[z] = len(C); C.append((of[v], v, n, t))
            r.append(wedge[z])
        if len({C[i][0] for i in r}) > 2: faces.append(r)
    S = np.array([c[0] for c in C]); CP = P[[c[1] for c in C]]; CP = pos[S]; CN = N[[c[2] for c in C]]; CT = T[[c[3] for c in C]] * size; Q = np.concatenate([CP, CN, CT], 1)
    ring = [set() for _ in pos]; [ring[S[c]].add(k) for k, f in enumerate(faces) for c in f]; gone = [[] for _ in faces]; lim = np.array([far * far, turn, dots])
    unit = lambda f: (lambda g: g / (np.linalg.norm(g) + 1e-12))(np.cross(CP[f[1]] - CP[f[0]], CP[f[2]] - CP[f[0]]))

    def attempt(u, v):
        """What the faces round u become when it moves onto v, and how bad that is (1 = just allowed); None when it can't."""
        both = ring[u] & ring[v]
        if not both or bone[u] != bone[v]: return None
        swap = {}
        for k in both:
            a = next(c for c in faces[k] if S[c] == u); b = next(c for c in faces[k] if S[c] == v)
            if swap.setdefault(a, b) != b: return None
        rest = [k for k in ring[u] if k not in both]
        if not rest: return None
        rim = {}
        for k in ring[u]:
            for c in faces[k]:
                if S[c] != u: rim[S[c]] = rim.get(S[c], 0) + 1
        edge = [s for s, n in rim.items() if n == 1]
        if (edge and v not in edge) or len(edge) > 2 or any(n > 2 for n in rim.values()): return None
        # No two faces back to back and no pinching: only the shared faces' third points may know both ends.
        third = {S[c] for k in both for c in faces[k]} - {u, v}; mine = {S[c] for k in ring[v] for c in faces[k]} - {u, v}
        if (set(rim) - {v}) & mine != third: return None
        new = []
        for k in rest:
            f = [swap.get(c) if S[c] == u else c for c in faces[k]]
            if None in f: return None
            a, b = unit(faces[k]), unit(f)
            if a @ b < .9 or np.linalg.norm(np.cross(CP[f[1]] - CP[f[0]], CP[f[2]] - CP[f[0]])) < 1e-4: return None
            new.append(f)
        ask = [g for k in ring[u] for g in gone[k]] + [Q[c] for c in swap]; G = np.array(ask); F = np.array(new); A = Q[F]
        # Each asks the face that suits it best: a point on an edge or a picture seam has a twin on either side.
        d, x, y = near(G[:, :3], A[:, 0, :3], A[:, 1, :3] - A[:, 0, :3], A[:, 2, :3] - A[:, 0, :3]); got = (1 - x - y)[..., None] * A[:, 0] + x[..., None] * A[:, 1] + y[..., None] * A[:, 2]; m = got[..., 3:6]; m = m / (np.sqrt((m * m).sum(2, keepdims=True)) + 1e-9); m = m - G[:, None, 3:6]
        cost = np.maximum(np.maximum(d / lim[0], np.sqrt((m * m).sum(2)) / turn), np.abs(got[..., 6:] - G[:, None, 6:]).max(2) / dots); n = cost.argmin(1); bad = cost.min(1).max()
        return (bad, rest, new, ask, n) if bad <= 1 else None

    def best(u):
        r = None
        for v in {S[c] for k in ring[u] for c in faces[k]} - {u}:
            a = attempt(u, v)
            if a and (r is None or a[0] < r[1][0]): r = v, a
        return r
    heap = []; wait = [None] * len(pos)        # the price last heard of each point; asked again only when its turn comes
    for u in range(len(pos)):
        b = best(u) if ring[u] else None
        if b: wait[u] = b[1][0]; heapq.heappush(heap, (wait[u], u))
    while heap:
        c, u = heapq.heappop(heap)
        if wait[u] != c or not ring[u]: continue
        b = best(u); wait[u] = None
        if not b: continue
        v, (bad, rest, new, ask, n) = b
        if bad > c * 1.3 + .05: wait[u] = bad; heapq.heappush(heap, (bad, u)); continue
        touched = {S[x] for k in ring[u] for x in faces[k]} - {u}
        for k in list(ring[u]):
            if k not in rest:
                for x in faces[k]: ring[S[x]].discard(k)
                faces[k] = None; gone[k] = []
        for k, f in zip(rest, new): faces[k] = f; gone[k] = []; ring[v].add(k)
        for g, j in zip(ask, n): gone[rest[j]].append(g)
        ring[u] = set()
        for w in touched:
            if wait[w] is None: wait[w] = bad; heapq.heappush(heap, (bad, w))
    keep = [f for f in faces if f]; lists = ([], [], []); at = ({}, {}, {}); f2 = []
    def give(i, key, row):
        if key not in at[i]: at[i][key] = len(lists[i]); lists[i].append(row)
        return at[i][key]
    for f in keep: f2.append((*zip(*[(give(0, S[c], (bone[S[c]], 0, *pos[S[c]])), give(1, (bone[S[c]], *np.round(CN[c], 2), ), (bone[S[c]], 0, *CN[c], 0, 0)), give(2, tuple(np.round(CT[c] / size, 4)), tuple(CT[c] / size))) for c in f]), b''))
    q.v, q.n, q.t, q.f = *lists, f2


def even(q):
    """Places to 1/128, normals to 1/128, picture places to 1/8192: nothing to see, but the file packs to half the size."""
    r = lambda x, k: tuple(round(c * k) / k for c in x)
    q.v = [(*v[:2], *r(v[2:5], 128)) for v in q.v]; q.n = [(*n[:2], *r(n[2:5], 128), *n[5:]) for n in q.n]; q.t = [r(t, 8192) for t in q.t]


def main():
    a = sys.argv[1:]; opt = {}
    while '--far' in a or '--turn' in a or '--dots' in a:
        i = next(i for i, x in enumerate(a) if x.startswith('--')); opt[a[i][2:]] = float(a[i + 1]); del a[i:i + 2]
    from PIL import Image
    import mufiles
    for p in a:
        m = bmd.load(p); was = os.path.getsize(p); n = [len(q.f) for q in m.meshes]
        for q in m.meshes:
            if len(q.f) < 200: even(q); continue
            size = (256, 256); x = os.path.join(os.path.dirname(p), q.file.rsplit('.', 1)[0])
            for e in ('-ui.ozj', '-ui.ozt', '.ozj', '.ozt', '.OZJ', '.OZT'):
                if os.path.exists(x + e): size = mufiles.read(x + e).size; break
            lighten(q, np.array(size, float), **opt); even(q)
        bmd.save(m, p); print(os.path.basename(p), n, '->', [len(q.f) for q in m.meshes], was // 1024, '->', os.path.getsize(p) // 1024, 'KB', flush=True)


if __name__ == '__main__': main()
