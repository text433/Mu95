#!/usr/bin/env python3
"""lokani.py: a smooth skin for models that move.

A model of the game ties every point to one bone, so a knee bends like a folded box.  Here the skin is rounded over all bones at once (curved faces through the
old points) and between two bones come new ones, which turn a quarter, a half and three quarters of the way in every key of every movement.  The knee then bends
in an arc.  The old points, the picture, the old bones and the movements themselves stay.

  skin = Skin(model, mesh); skin.cut(length, times); skin.store(...); blend(model, [...]) is called by store
"""
import os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '..'), os.path.join(HERE, '..', 'viss')]
import bmd, detail
unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)


def poses(m):
    """The bones of the model in every key of every movement: a list of (keys, bones, 4, 4)."""
    out = []
    for a in range(len(m.actions)):
        keys = []
        for k in range(m.actions[a].keys):
            g = []
            for b in m.bones:
                if b.dummy or not b.act or not b.act[a][0]: g.append(np.eye(4)); continue
                here = detail.euler_matrix(b.act[a][0][k], b.act[a][1][k]); g.append(g[b.parent] @ here if 0 <= b.parent < len(g) else here)
            keys.append(g)
        out.append(np.array(keys))
    return out


def quat(R):
    """Rotation matrices -> quaternions (w, x, y, z)."""
    R = np.asarray(R); out = np.zeros(R.shape[:-2] + (4,)); K = np.zeros(R.shape[:-2] + (4, 4)); a = R
    K[..., 0, 0] = a[..., 0, 0] + a[..., 1, 1] + a[..., 2, 2]; K[..., 1, 1] = a[..., 0, 0] - a[..., 1, 1] - a[..., 2, 2]; K[..., 2, 2] = a[..., 1, 1] - a[..., 0, 0] - a[..., 2, 2]; K[..., 3, 3] = a[..., 2, 2] - a[..., 0, 0] - a[..., 1, 1]
    for i, j, v in ((0, 1, a[..., 2, 1] - a[..., 1, 2]), (0, 2, a[..., 0, 2] - a[..., 2, 0]), (0, 3, a[..., 1, 0] - a[..., 0, 1]), (1, 2, a[..., 0, 1] + a[..., 1, 0]), (1, 3, a[..., 0, 2] + a[..., 2, 0]), (2, 3, a[..., 1, 2] + a[..., 2, 1])): K[..., i, j] = K[..., j, i] = v
    return np.linalg.eigh(K)[1][..., -1]


def matrix(q):
    w, x, y, z = np.moveaxis(unit(q), -1, 0)
    return np.stack([np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], -1), np.stack([2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], -1), np.stack([2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)], -1)], -2)


def euler(R):
    """The three angles of the game for a rotation (the other way round of detail.euler_matrix)."""
    return np.array([np.arctan2(R[2, 1], R[2, 2]), np.arcsin(np.clip(-R[2, 0], -1, 1)), np.arctan2(R[1, 0], R[0, 0])])


def between(m, G, a, b, t, c):
    """A new bone that goes `t` of the way from bone a to bone b; `c` is the place (first pose) about which it sits.  -> its number"""
    z = bmd.Record(); z.dummy, z.name, z.parent, z.act = 0, f'mid{len(m.bones)}', a, []; A, Z = np.linalg.inv(G[0][0][a]), np.linalg.inv(G[0][0][b])
    for g in G:
        Da, Db = g[:, a] @ A, g[:, b] @ Z; qa, qb = quat(Da[:, :3, :3]), quat(Db[:, :3, :3]); qb = np.where((qa * qb).sum(1, keepdims=True) < 0, -qb, qb); R = matrix(qa * (1 - t) + qb * t); o = (Da @ [*c, 1])[:, :3] * (1 - t) + (Db @ [*c, 1])[:, :3] * t; pos, rot, last = [], [], None
        for k in range(len(g)):
            X = np.eye(4); X[:3, :3], X[:3, 3] = R[k], o[k]; L = np.linalg.inv(g[k, a]) @ X; e = euler(L[:3, :3])
            if last is not None: e = last + (e - last + np.pi) % (2 * np.pi) - np.pi
            pos.append(tuple(map(float, L[:3, 3]))); rot.append(tuple(map(float, e))); last = e
        z.act.append((pos, rot))
    m.bones.append(z); return len(m.bones) - 1


def add(m, G, parent, turns):
    """A new bone under `parent`; turns: for every movement the places (4x4) of the bone in each key.  -> its number"""
    z = bmd.Record(); z.dummy, z.name, z.parent, z.act = 0, f'mid{len(m.bones)}', parent, []
    for g, X in zip(G, turns):
        pos, rot, last = [], [], None
        for k in range(len(g)):
            L = np.linalg.inv(g[k, parent]) @ X[k]; e = euler(L[:3, :3])
            if last is not None: e = last + (e - last + np.pi) % (2 * np.pi) - np.pi
            pos.append(tuple(map(float, L[:3, 3]))); rot.append(tuple(map(float, e))); last = e
        z.act.append((pos, rot))
    m.bones.append(z); return len(m.bones) - 1


def shared(m, G, skins, count, parent, rounds=14, seed=1):
    """For a sheet whose bones turn far from each other: where every point should go is the mean of its bones (as the old flat faces went); then `count` new bones that lead
    the points there best, each with its own patch of the sheet.  -> for every skin the numbers of the bones of its points"""
    P = np.concatenate([x.P for x in skins]); W = np.concatenate([x.W for x in skins]); W = W / W.sum(1, keepdims=True); use = np.where(W.max(0) > 1e-6)[0]; H = np.concatenate([P, np.ones((len(P), 1))], 1); A = np.linalg.inv(G[0][0][use])
    Y = np.concatenate([np.einsum('pb,kbij,pj->kpi', W[:, use], g[:, use] @ A, H)[..., :3] for g in G]); rng = np.random.default_rng(seed); Z = Y.transpose(1, 0, 2).reshape(len(P), -1) / np.sqrt(len(Y)); mid = [int(rng.integers(len(P)))]
    for _ in range(count - 1): mid.append(int(np.min([((Z - Z[i]) ** 2).sum(1) for i in mid], 0).argmax()))                     # patches start far from each other
    own = np.argmin([((Z - Z[i]) ** 2).sum(1) for i in mid], 0); fit, Q = [None] * count, P.copy()
    for _ in range(rounds):
        far = np.full((count, len(P)), np.inf)
        for c in range(count):
            i = own == c
            if i.sum() < 4: continue
            a, b = Q[i].mean(0), Y[:, i].mean(1); U, _, V = np.linalg.svd(np.einsum('pi,kpj->kij', Q[i] - a, Y[:, i] - b[:, None])); d = np.ones((len(Y), 3)); d[:, 2] = np.sign(np.linalg.det(np.einsum('kji,kaj->kia', V, U))); R = np.einsum('kji,kj,kaj->kia', V, d, U)
            fit[c] = a, R, b; far[c] = ((np.einsum('kij,pj->kpi', R, np.einsum('kji,kpj->pi', R, Y - b[:, None]) / len(Y)) + b[:, None] - Y) ** 2).sum(2).mean(0)
        own = far.argmin(0)
        for c in np.unique(own): a, R, b = fit[c]; i = own == c; Q[i] = a + np.einsum('kji,kpj->pi', R, Y[:, i] - b[:, None]) / len(Y)      # the patch itself: the mean of its shapes
    num, cut = {}, np.cumsum([0] + [len(g) for g in G])
    for c in np.unique(own): a, R, b = fit[c]; X = np.tile(np.eye(4), (len(Y), 1, 1)); X[:, :3, :3], X[:, :3, 3] = R, b; num[c] = add(m, G, parent, [X[i:j] for i, j in zip(cut, cut[1:])])
    for c in np.unique(own): a, R, b = fit[c]; i = own == c; Q[i] = (Q[i] - a) @ R[0].T + b[0]
    bone = np.array([num[c] for c in own]); print('  shared bones', len(num), 'mean miss', round(float(np.sqrt(far.min(0).mean())), 2), 'worst', round(float(np.sqrt(far.min(0).max())), 2)); n = np.cumsum([0] + [len(x.P) for x in skins])
    for x, i, j in zip(skins, n, n[1:]): x.P = Q[i:j]
    return [bone[i:j] for i, j in zip(n, n[1:])]


class Skin:
    """One mesh in its first pose: points that know how much of each bone moves them."""
    def __init__(self, m, q, faces=None, crease=70.):
        self.m, self.q = m, q; self.G = poses(m); B = self.G[0][0]; n = len(m.bones); at = {}; self.P, self.W, self.F, self.T = [], [], [], []
        for j in faces if faces is not None else range(len(q.f)):
            f = q.f[j]; v = []
            for i in f[0][:3]:
                b = q.v[i][0]; p = B[b][:3] @ [*q.v[i][2:5], 1]; k = tuple(np.round(p, 1))
                if k not in at: at[k] = len(self.P); self.P.append(p); self.W.append(np.zeros(n))
                self.W[at[k]][b] = 1; v.append(at[k])
            if len(set(v)) == 3: self.F.append(v); self.T.append([q.t[i][:2] for i in f[2][:3]])
        self.P, self.F, self.T = np.array(self.P), np.array(self.F), np.array(self.T, float); self.W = np.array(self.W); self.W /= self.W.sum(1, keepdims=True); self.corners(crease)

    @classmethod
    def raw(cls, m, q, P, F, T, W, N=None, crease=70.):
        """A skin from points, faces, places in the picture (three to a face), shares of the bones and, if given, normals of the points."""
        x = cls.__new__(cls); x.m, x.q, x.G = m, q, poses(m); x.P, x.F, x.T, x.W = np.array(P, float), np.array(F), np.array(T, float), np.array(W, float); x.corners(crease)
        if N is not None: x.N = np.array(N, float)[x.F]
        return x

    def find(self, uv):
        """Places in the picture -> points on the skin, normals, shares of the bones."""
        out = []; a, b, c = self.T[:, 0], self.T[:, 1], self.T[:, 2]; d = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (c[:, 0] - a[:, 0]) * (b[:, 1] - a[:, 1]); d = np.where(abs(d) < 1e-9, 1e-9, d); N = self.points()
        for u, v in np.reshape(uv, (-1, 2)):
            y = ((u - a[:, 0]) * (c[:, 1] - a[:, 1]) - (c[:, 0] - a[:, 0]) * (v - a[:, 1])) / d; z = ((b[:, 0] - a[:, 0]) * (v - a[:, 1]) - (u - a[:, 0]) * (b[:, 1] - a[:, 1])) / d; w = np.stack([1 - y - z, y, z], 1); j = w.min(1).argmax(); k = w[j].clip(-.3, 1.3); k = k / k.sum(); f = self.F[j]; out.append((k @ self.P[f], unit(k @ N[f]), (k.clip(0) / k.clip(0).sum()) @ self.W[f]))
        return tuple(np.array(x) for x in zip(*out))

    def push(self, by): self.P = self.P + self.points() * by; return self

    def thick(self, by):
        """A sheet gets a back `by` behind it and a wall along its open edge."""
        n, N, P, F = len(self.P), self.points(), self.P, self.F; rim = [(f[i], f[(i + 1) % 3], j, i) for j, f in enumerate(F) for i in range(3) if len(self.edge[tuple(sorted((f[i], f[(i + 1) % 3])))]) == 1]; faces, t, m = list(map(list, F)), list(self.T), list(self.N)
        for f, x, k in zip(F, self.T, self.N): faces.append([f[0] + n, f[2] + n, f[1] + n]); t.append(x[[0, 2, 1]]); m.append(-k[[0, 2, 1]])
        for a, b, j, i in rim: o = unit(np.cross(P[b] - P[a], N[a])); x, y = self.T[j][i], self.T[j][(i + 1) % 3]; faces += [[b, a, a + n], [b, a + n, b + n]]; t += [np.array([y, x, x]), np.array([y, x, y])]; m += [np.array([o] * 3)] * 2
        self.P, self.W = np.concatenate([P, P - N * by]), np.concatenate([self.W, self.W]); self.F, self.T, self.N = np.array(faces), np.array(t), np.array(m); self.edge = {}
        return self

    def corners(self, crease, also=()):
        """A normal for every corner; an edge sharper than `crease` degrees stays an edge, if it is not among those that are `also` soft."""
        P, F = self.P, self.F; g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); u = unit(g); edge = {}; self.N = np.zeros((len(F), 3, 3)); near = {}
        for j, f in enumerate(F):
            for i in range(3): edge.setdefault(tuple(sorted((f[i], f[(i + 1) % 3]))), []).append(j); near.setdefault(f[i], []).append((j, i))
        soft = {k: len(v) == 2 and (k in also or u[v[0]] @ u[v[1]] > np.cos(np.radians(crease))) for k, v in edge.items()}
        for p, ring in near.items():
            left = dict(ring)
            while left:
                group, todo = [], [next(iter(left))]
                while todo:
                    j = todo.pop()
                    if j not in left: continue
                    group.append((j, left.pop(j)))
                    for o in F[j]:
                        k = tuple(sorted((p, o)))
                        if o != p and soft.get(k): todo += [x for x in edge[k] if x in left]
                n = np.zeros(3)
                for j, i in group: a, b = P[F[j, (i + 1) % 3]] - P[p], P[F[j, i - 1]] - P[p]; n += u[j] * np.arccos(np.clip(unit(a) @ unit(b), -1, 1))
                for j, i in group: self.N[j, i] = unit(n)
        self.edge, self.soft = edge, soft

    stiff = False                                            # True: an edge between two bones is never cut, for models that may get no new bones

    def across(self, a, b): return self.stiff and self.W[a].argmax() != self.W[b].argmax()

    def cut(self, length, times=3, round_=1.):
        """Halves every edge longer than `length`, `times` times; the new point lies on the curve between the two normals."""
        for _ in range(times):
            P, W, F, T, N = list(self.P), list(self.W), self.F, self.T, self.N; mid, nf, nt, nn, soft = {}, [], [], [], {}
            for (a, b), js in self.edge.items():
                d = self.P[b] - self.P[a]
                if np.linalg.norm(d) <= length or self.across(a, b): continue
                p = (self.P[a] + self.P[b]) / 2
                if self.soft[a, b] or len(js) == 2 and np.linalg.norm(d) > 0:
                    lift = []
                    for j in js: f = list(F[j]); na, nb = N[j, f.index(a)], N[j, f.index(b)]; lift.append(((d @ nb) * nb - (d @ na) * na) / 8)
                    p = p + np.mean(lift, 0) * round_ * (1. if self.soft[a, b] else .6)
                mid[a, b] = len(P); P.append(p); W.append((self.W[a] + self.W[b]) / 2)
            if not mid: break
            for j, f in enumerate(F):
                t, n = T[j], N[j]; e = [mid.get(tuple(sorted((f[i], f[(i + 1) % 3])))) for i in range(3)]; C = [(f[i], t[i], n[i]) for i in range(3)]; E = []
                for i in range(3):
                    a, b = i, (i + 1) % 3; d = self.P[f[b]] - self.P[f[a]]; s = n[a] + n[b]; h = unit(s - 2 * (d @ s) / max(d @ d, 1e-9) * d); E.append((e[i], (t[a] + t[b]) / 2, unit(n[a] + 2 * h * np.linalg.norm(s) / 2 + n[b])))
                def put(*c): nf.append([x[0] for x in c]); nt.append([x[1] for x in c]); nn.append([x[2] for x in c])
                k = sum(x is not None for x in e)
                if k == 0: put(*C)
                elif k == 3: put(C[0], E[0], E[2]); put(E[0], C[1], E[1]); put(E[2], E[1], C[2]); put(*E)
                elif k == 1: i = [x is not None for x in e].index(True); put(C[i], E[i], C[i - 1]); put(E[i], C[(i + 1) % 3], C[i - 1])
                else:
                    i = e.index(None); a, b, c = C[i], C[(i + 1) % 3], C[i - 1]; x, y = E[(i + 1) % 3], E[i - 1]; put(y, x, c)
                    if np.linalg.norm(P[a[0]] - P[x[0]]) < np.linalg.norm(P[b[0]] - P[y[0]]): put(a, b, x); put(a, x, y)
                    else: put(a, b, y); put(b, x, y)
            old = self.soft; self.P, self.W, self.F, self.T, self.N = np.array(P), np.array(W), np.array(nf), np.array(nt), np.array(nn); edge = {}
            for j, f in enumerate(self.F):
                for i in range(3): edge.setdefault(tuple(sorted((f[i], f[(i + 1) % 3]))), []).append(j)
            hard = {k for k, v in old.items() if not v}; halves = {tuple(sorted((x, mid[k]))) for k in hard if k in mid for x in k}; self.edge = edge; self.soft = {k: k not in hard and k not in halves and len(v) == 2 for k, v in edge.items()}
        return self

    def points(self):
        """A normal for every point (the mean of its corners)."""
        n = np.zeros_like(self.P); np.add.at(n, self.F.ravel(), self.N.reshape(-1, 3)); return unit(n)

    def raise_(self, height):
        """Moves the points along their normals by height(u, v) and bends the corners' normals with them."""
        z, k = np.zeros(len(self.P)), np.zeros(len(self.P)); h = height(self.T.reshape(-1, 2)); np.add.at(z, self.F.ravel(), h); np.add.at(k, self.F.ravel(), 1); before = self.flat(); self.P = self.P + self.points() * (z / np.maximum(k, 1))[:, None]; after = self.flat()
        turn = lambda u: self.spread(u); a, b = turn(before), turn(after); self.N = unit(self.N + (b - a)); return self

    def flat(self): P, F = self.P, self.F; return np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])

    def spread(self, g):
        n = np.zeros_like(self.P); np.add.at(n, self.F.ravel(), np.repeat(unit(g), 3, 0)); return unit(n)[self.F]

    def smooth(self, times=2):
        """The share of the bones runs softly from point to point."""
        e = np.array([k for k in self.edge]); W = self.W
        for _ in range(times): s, k = W.copy(), np.ones(len(W)); np.add.at(s, e[:, 0], W[e[:, 1]]); np.add.at(s, e[:, 1], W[e[:, 0]]); np.add.at(k, e.ravel(), 1); W = s / k[:, None]
        self.W = W; return self

    def bones(self, steps=4, least=3, made=None):
        """Each point gets one bone: an old one, or a new one between the two that move it most.  -> its number for every point"""
        top = np.argsort(-self.W, 1)[:, :2]; w = np.take_along_axis(self.W, top, 1); t = np.round(w[:, 1] / np.maximum(w.sum(1), 1e-9) * steps).astype(int); bone = top[:, 0].copy(); groups = {}
        for i, ((a, b), s) in enumerate(zip(top, t)):
            if s: a, b, s = (a, b, s) if a < b else (b, a, steps - s); groups.setdefault((int(a), int(b), int(s)), []).append(i)
        for (a, b, s), i in groups.items():
            if len(i) < least: bone[i] = a if s * 2 < steps else b; continue
            mids, k = self.m.__dict__.setdefault('mids', {}), (a, b, round(s / steps, 3))                                 # several skins of one model share their new bones
            if k not in mids: mids[k] = between(self.m, self.G, a, b, s / steps, self.P[i].mean(0))
            bone[i] = mids[k]
        return bone

    def store(self, q=None, bone=None, first=True, steps=4):
        """Writes the faces into the mesh (q, or the one it came from); first: in place of what was there."""
        q = q or self.q; bone = self.bones(steps) if bone is None else bone; B = poses(self.m)[0][0]
        if first: q.v, q.n, q.t, q.f = [], [], [], []
        o = len(q.v)
        for p, b in zip(self.P, bone): R = B[b]; q.v.append((int(b), 0, *map(float, R[:3, :3].T @ (p - R[:3, 3]))))
        nk, tk = {}, {}
        for f, t, n in zip(self.F, self.T, self.N):
            a, c = [], []
            for i in range(3):
                b = int(bone[f[i]]); k = (b, *np.round(n[i], 2))
                if k not in nk: nk[k] = len(q.n); q.n.append((b, 0, *map(float, B[b][:3, :3].T @ n[i]), 0, 0))
                a.append(nk[k]); k = tuple(np.round(t[i], 4))
                if k not in tk: tk[k] = len(q.t); q.t.append(tuple(map(float, t[i])))
                c.append(tk[k])
            q.f.append((tuple(int(x) + o for x in f), tuple(a), tuple(c), b''))
        return q


def tube(m, q, C, R, W, U, k=7, up=None):
    """A round rod along the points C with the radii R; U: two places in the picture for every point, one for either side of the rod."""
    C, R, U = np.array(C, float), np.array(R, float), np.array(U, float); n = len(C); t = unit(np.gradient(C, axis=0)); side = np.zeros_like(C); s = unit(np.cross(t[0], up if up is not None else [0, 0, 1.])); side[0] = s
    for i in range(1, n): s = unit(s - (s @ t[i]) * t[i]); side[i] = s
    top = np.cross(t, side); a = np.arange(k + 1) / k * 2 * np.pi; D = np.cos(a)[None, :, None] * side[:, None] + np.sin(a)[None, :, None] * top[:, None]; P = (C[:, None] + R[:, None, None] * D).reshape(-1, 3); mix = (.5 + .5 * np.cos(a))[None, :, None]; T = (U[:, None, 0] * mix + U[:, None, 1] * (1 - mix)).reshape(-1, 2)
    F = np.array([f for i in range(n - 1) for j in range(k) for b in [i * (k + 1) + j] for f in ((b, b + k + 2, b + 1), (b, b + k + 1, b + k + 2))]); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); d = D.reshape(-1, 3); F = np.where((np.einsum('ij,ij->i', g, d[F].mean(1)) < 0)[:, None], F[:, ::-1], F)
    return Skin.raw(m, q, P, F, T[F], np.repeat(np.array(W, float), k + 1, 0), d)


def parts(q, B):
    """The faces of a mesh in the pieces that hang together, in the order of their first face."""
    key, up = {}, {}
    def top(a):
        while up[a] != a: a = up[a]
        return a
    spot = [key.setdefault(tuple(np.round(B[v[0]][:3] @ [*v[2:5], 1], 1)), len(key)) for v in q.v]; up.update({i: i for i in range(len(key))})
    for f in q.f: a, b, c = (spot[i] for i in f[0][:3]); up[top(b)] = top(a); up[top(c)] = top(a)
    out = {}; [out.setdefault(top(spot[f[0][0]]), []).append(j) for j, f in enumerate(q.f)]; return list(out.values())
