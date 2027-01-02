#!/usr/bin/env python3
"""jajamie.py <original Content> <output Content> [Rider01 Rider02]: the mounts.

Uniria (Rider01) gets a round body whose back and knees bend in an arc (lokani.py), a mane of real locks, reins of round leather, plates of iron with rivets.
Dinorant (Rider02) gets the same skin, and wings with bones in them.  The pictures, the colours and the movements stay.
"""
import os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '..'), os.path.join(HERE, '..', 'viss')]
import bmd
from lokani import Skin, tube, parts, poses, unit, add
from sparni import spline
from vieglak import lighten, even


def along(nodes, bones, n, count):
    """A smooth line through the nodes and the shares of the bones on it."""
    s = np.linspace(0, 1, n); P = spline3(nodes, s); k = np.linspace(0, 1, len(nodes)); W = np.zeros((n, count))
    for i, b in enumerate(bones): W[:, b] += np.interp(s, k, np.eye(len(nodes))[i])
    return P, W


def spline3(p, s):
    p = np.asarray(p, float); n = len(p) - 1; x = np.asarray(s) * n; i = np.minimum(x.astype(int), n - 1); t = (x - i)[:, None]; m = np.gradient(p, axis=0)
    return (2 * t ** 3 - 3 * t ** 2 + 1) * p[i] + (t ** 3 - 2 * t ** 2 + t) * m[i] + (-2 * t ** 3 + 3 * t ** 2) * p[i + 1] + (t ** 3 - t ** 2) * m[i + 1]


def lock(m, q, root, way, side, long, wide, w, uv, seg=5, fall=(0, .3, -.6), face=(0, .4, .8)):
    """One lock of hair: a folded leaf that bows towards `fall`."""
    s = np.linspace(0, 1, seg + 1); C = root + way * (s * long)[:, None] + np.array(fall) * (s ** 2 * long)[:, None]; t = unit(np.gradient(C, axis=0)); a = unit(side - (t @ side)[:, None] * t); o = np.cross(t, a); r = wide * np.minimum(1, .55 + 2 * s) * (1 - s ** 1.8) ** .8 + .05
    P = np.stack([C - a * r[:, None], C + o * (r * .55)[:, None], C + a * r[:, None]], 1).reshape(-1, 3); N = unit(unit(np.stack([-a + o, o, a + o], 1)).reshape(-1, 3) * .45 + np.array(face)); u0, u1, v0, v1 = uv; U = np.stack([np.tile([u0, (u0 + u1) / 2, u1], seg + 1), np.repeat(v0 + (v1 - v0) * s, 3)], 1)
    F = np.array([f for i in range(seg) for j in range(2) for b in [i * 3 + j] for f in ((b, b + 1, b + 4), (b, b + 4, b + 3))]); return P, F, U, N, np.repeat(w[None], len(P), 0)


def join(m, q, pieces):
    P, F, T, N, W, n = [], [], [], [], [], 0
    for p, f, u, k, w in pieces: P.append(p); F.append(f + n); T.append(u[f]); N.append(k); W.append(w); n += len(p)
    return Skin.raw(m, q, np.concatenate(P), np.concatenate(F), np.concatenate(T), np.concatenate(W), np.concatenate(N))


def rivet(m, q, skin, uv, r, size):
    """A round head of a rivet at a place of the picture."""
    c, n, w = (x[0] for x in skin.find([uv])); a = unit(np.cross(n, [0, 0, 1.])); b = np.cross(n, a); P, U, N = [c + n * r * .75], [uv], [n]; k = 8
    for e, h in ((.6, .6), (1., 0.)):
        for i in range(k): x, y = np.cos(i / k * 2 * np.pi), np.sin(i / k * 2 * np.pi); d = a * x + b * y; P.append(c + d * r * e + n * r * h); U.append((uv[0] + x * size * e, uv[1] - y * size * e)); N.append(unit(d * e + n * (h + .25)))
    F = [(0, 1 + i, 1 + (i + 1) % k) for i in range(k)] + [f for i in range(k) for f in ((1 + i, 1 + k + i, 1 + k + (i + 1) % k), (1 + i, 1 + k + (i + 1) % k, 1 + (i + 1) % k))]; P = np.array(P); F = np.array(F); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); F = np.where((g @ n < 0)[:, None], F[:, ::-1], F)
    return P, F, np.array(U, float), np.array(N), np.repeat(w[None], len(P), 0)


def uniria(m):
    """Body, mask, saddle and two plates in one mesh; ears, mane and reins in the other."""
    B = poses(m)[0][0]; q, h = m.meshes; old, hair = parts(q, B), parts(h, B); count = len(m.bones); skins = [Skin(m, q, f) for f in old]; soft = Skin(m, h, hair[0]); body, mask, saddle = skins[0].cut(9).smooth(2), skins[1].cut(9).push(.9), skins[2].cut(9).push(1.2)
    plates = [x.cut(11, 2).push(3.4) for x in skins[3:5]]; heads = [join(m, q, [rivet(m, q, x, uv, 2.1, .03) for uv in ((.156, .62), (.344, .65), (.081, .905), (.384, .93))]) for x in plates]; [x.thick(1.8) for x in plates]; ears = [Skin(m, h, f) for f in hair if all(h.v[i][0] == 20 for j in f for i in h.f[j][0][:3])]
    rng = np.random.default_rng(4); low, high = np.array([(0, -20, 131), (0, -26, 155), (0, -45, 184), (0, -72, 187)], float), np.array([(0, -10, 139), (0, -9, 162), (0, -27, 200), (0, -76, 219)], float); locks = []
    for i in range(132):
        s = (i + rng.random()) / 132; r, e = spline3(low, [s])[0], spline3(high, [s])[0]; x = (-1, 0, 1)[i % 3] + rng.normal(0, .25); w = body.W[((body.P - r) ** 2).sum(1).argmin()]; d = e - r; long = np.linalg.norm(d) * rng.uniform(.95, 1.35); d = unit(d + [x * 13, rng.normal(0, 3.), rng.normal(0, 3.)]); u = rng.uniform(.06, .86)
        locks.append(lock(m, h, r + [x * 2.2, 0, 0], d, unit(np.cross(d, [1., 0, 0]) + [0, 1e-3, 0]), long, rng.uniform(1.9, 3.1), w, (u, u + .08, .40, .17), fall=(x * .30 + rng.normal(0, .08), .30 + rng.normal(0, .1), -.72 + rng.normal(0, .12)), face=(x * .45, .35, .8)))
    reins = []
    for x in (1, -1): P, W = along([(0, -18.5, 131), (x * 20.5, -24.5, 117), (x * 26, -39, 108.5), (x * 24, -60.5, 119), (x * 17, -80, 144.5), (x * 5, -90.5, 167.5)], (3, 3, 3, 18, 19, 20), 20, count); v = .56 + .38 * (np.arange(20) % 2); reins.append(tube(m, h, P, np.full(20, 1.25), W, np.stack([np.stack([np.full(20, .74), v], 1), np.stack([np.full(20, .97), v], 1)], 1), k=6))
    for first, x in zip((True,) + (False,) * 9, (body, mask, saddle, *plates, *heads)): x.store(q, first=first)
    for first, x in zip((True,) + (False,) * 9, (join(m, h, locks), *ears, *reins)): x.store(h, first=first)


J = (.442, .24)                                                                                                     # the wrist, from where the fingers go
HEM = ((.022, .02), (.04, .212), (.06, .565), (.236, .746), (.437, .96), (.658, .905), (.765, .90), (.94, .985))     # corners of the skin on its edge
RAYS = ((2, 1.9), (3, 1.6), (4, 1.8))                                                                               # corners at the ends of the fingers, and how thick the fingers are


def wing(m, h, faces, G):
    """A wing of the dinorant.  Its bones turn and draw apart a lot between standing and flying, so each new point gets a bone of its own that stays exactly on the old wing:
    the skin never breaks.  -> skins with the bones of their points"""
    ids = sorted({i for j in faces for i in h.f[j][0][:3]}); at = {}
    for j in faces:
        for v, n, t in zip(*(h.f[j][k][:3] for k in range(3))): at.setdefault(v, (np.array(h.t[t], float), h.v[v][0], np.array([*h.v[v][2:5], 1.])))
    uv = np.array([at[i][0] for i in ids]); bone = [at[i][1] for i in ids]; Y = np.array([np.concatenate([(g[:, at[i][1]] @ at[i][2])[:, :3] for g in G]) for i in ids]); cut = np.cumsum([0] + [len(g) for g in G]); near = lambda p: int(((uv - p) ** 2).sum(1).argmin())
    hem = {near(p) for p in HEM}; num = {i: k for k, i in enumerate(ids)}; tri = [[num[i] for i in h.f[j][0][:3]] for j in faces]; sheet = [t for t in tri if hem & set(t)]; way = lambda a, b, c: np.cross(Y[b] - Y[a], Y[c] - Y[a])
    face = [unit(way(*t)) for t in sheet]; old = [unit(np.array(m_n(h, G, j))) for j, t in zip(faces, tri) if hem & set(t)]; sign = [1. if (f[0] * o).sum() > 0 else -1. for f, o in zip(face, old)]; face = [f * s for f, s in zip(face, sign)]

    def node(c, d, n):                                                                                                # a bone at the places c, along d, upright on n (all in every key)
        x = unit(d); z = unit(n - (n * x).sum(1, keepdims=True) * x); F = np.stack([x, np.cross(z, x), z], 2); R = F @ F[0].T; X = np.tile(np.eye(4), (len(c), 1, 1)); X[:, :3, :3], X[:, :3, 3] = R, c; return add(m, G, 21, [X[i:j] for i, j in zip(cut, cut[1:])])

    edges = {}; [edges.setdefault(tuple(sorted((t[i], t[(i + 1) % 3]))), []).append(k) for k, t in enumerate(sheet) for i in range(3)]; wrist = near(J); ray = {tuple(sorted((wrist, near(HEM[k])))): r for k, r in RAYS}
    P, U, N, W, at_v, out = [], [], [], [], {}, []
    def put(p, u, n, b): P.append(p); U.append(u); N.append(unit(n)); W.append(b); return len(P) - 1
    for v in sorted({i for t in sheet for i in t}): at_v[v] = put(Y[v][0], uv[v], sum(face[k][0] for k, t in enumerate(sheet) if v in t), bone[v])
    mid, pairs = {}, {}
    for (a, b), k in edges.items():
        n = sum(face[i] for i in k); c = (Y[a] + Y[b]) / 2; long = np.linalg.norm(Y[b][0] - Y[a][0]); inner = near(HEM[0]) in (a, b) and not (hem - {near(HEM[0])}) & {a, b} or not hem & {a, b}; rod = (a, b) in ray or inner; up = 0 if rod else .085 * long if len(k) > 1 else .065 * long; pair = tuple(sorted((bone[a], bone[b]))); b_ = bone[a] if bone[a] == bone[b] else pairs.get(pair) if inner else None
        if b_ is None:
            b_ = node(c, Y[b] - Y[a], n)
            if inner: pairs[pair] = b_                                           # edges side by side inside the arm
        mid[a, b] = put(c[0] + unit(n[0]) * up, (uv[a] + uv[b]) / 2, n[0], b_)
    F = []
    for t, s in zip(sheet, sign):
        if s < 0: t = t[::-1]
        a, b, c = (at_v[i] for i in t); x, y, z = (mid[tuple(sorted(e))] for e in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0]))); F += [(a, x, z), (x, b, y), (z, y, c), (x, y, z)]
    F = np.array(F); g = np.cross(np.array(P)[F[:, 1]] - np.array(P)[F[:, 0]], np.array(P)[F[:, 2]] - np.array(P)[F[:, 0]]); N2 = np.zeros((len(P), 3)); [np.add.at(N2, F[:, i], g) for i in range(3)]; x = Skin.raw(m, h, P, F, np.array(U)[F], np.zeros((len(P), 1)), unit(N2)); out.append((x, np.array(W)))

    def rod(rings, n, k=7):                                                                                           # rings: (centre, radius, bone, place in the picture)
        C = np.array([r[0] for r in rings]); L = np.array([r[3] for r in rings]); t = np.gradient(L, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]; o = np.stack([-t[:, 1] * .5, t[:, 0]], 1) * np.array([r[4] for r in rings])[:, None]
        x = tube(m, h, C, [r[1] for r in rings], np.zeros((len(C), 1)), np.stack([L + o, L - o], 1), k=k, up=n[0]); x.N = unit(x.N * .6 + unit(n[0])); out.append((x, np.repeat([r[2] for r in rings], k + 1)))
    for (a, b), r in ray.items():
        if a != wrist: a, b = b, a
        n = sum(face[i] for i in edges[tuple(sorted((a, b)))]); d = Y[b] - Y[a]; rod([(Y[a][0] + d[0] * t, r * w, node(Y[a] + d * t, d, n), uv[a] * (1 - t) + uv[b] * t, .012) for t, w in ((.02, 1.1), (.5, .8), (.97, .15))], n, 6)
    # The arm: the old bars, each side bowed out in the middle.  Both ends of a bar stay on their bones, so it moves as it did.
    bar = [(t, j) for t, j in zip(tri, faces) if not hem & set(t) or near(HEM[0]) in t and not (hem - {near(HEM[0])}) & set(t)]; up = {}; P, T, N, W, F, at_p, cut_ = [], [], [], [], [], {}, {}
    for t, j in bar:
        for v, k in zip(t, h.f[j][1][:3]): up[v] = up.get(v, 0) + G[0][0][h.n[k][0]][:3, :3] @ np.array(h.n[k][2:5], float)
    up = {v: unit(n) for v, n in up.items()}
    def spot(v):
        if v not in at_p: at_p[v] = len(P); P.append(Y[v][0]); N.append(up[v]); W.append(bone[v]); T.append(uv[v])
        return at_p[v]
    def split(a, b):                                                                                                  # a side across the bar -> its middle, pushed out
        if abs(uv[a][0] - uv[b][0]) > .06 or a == b: return None
        k = (min(a, b), max(a, b))
        if k not in cut_: d = Y[k[1]][0] - Y[k[0]][0]; x, y = up[k[0]], up[k[1]]; cut_[k] = len(P); P.append((Y[a][0] + Y[b][0]) / 2 - ((d @ x) * x - (d @ y) * y) * .19); N.append(unit(x + y)); W.append(bone[k[0]]); T.append((uv[a] + uv[b]) / 2)
        return cut_[k]
    for t, j in bar:
        r = [spot(v) for v in t]; m_ = [split(t[i], t[(i + 1) % 3]) for i in range(3)]; i = next((i for i in range(3) if m_[i] is not None), None); more = sum(x is not None for x in m_)
        if more == 0: F.append(r)
        elif more == 3: F += [(r[0], m_[0], m_[2]), (m_[0], r[1], m_[1]), (m_[2], m_[1], r[2]), tuple(m_)]
        elif more == 1: F += [(r[i], m_[i], r[(i + 2) % 3]), (m_[i], r[(i + 1) % 3], r[(i + 2) % 3])]
        else:
            i = next(i for i in range(3) if m_[i] is None); a_, b_, c_ = r[i], r[(i + 1) % 3], r[(i + 2) % 3]; x, y = m_[(i + 1) % 3], m_[(i + 2) % 3]; F += [(a_, b_, x), (a_, x, y), (y, x, c_)]
    F = np.array(F); x = Skin.raw(m, h, P, F, np.array(T)[F], np.zeros((len(P), 1)), np.array(N)); out.append((x, np.array(W))); return out


def m_n(h, G, j):
    """The normal of an old face in the first pose, from the normals written at its corners."""
    return sum(G[0][0][h.v[v][0]][:3, :3] @ np.array(h.n[n][2:5], float) for v, n in zip(h.f[j][0][:3], h.f[j][1][:3]))


def dinorant(m):
    """Body and armour round; wings with a round arm, round fingers and a skin that swells between them."""
    B = poses(m)[0][0]; q, h = m.meshes; old, wings = parts(q, B), parts(h, B); skins, rods = [], []
    for f in old:
        n = len(f); x = Skin(m, q, f, crease=62. if n in (44, 36, 26) else 72.); x.cut(9. if n > 300 else 7.); skins.append(x.smooth(2) if n > 300 else x.push(1.6) if n == 54 else x.push(.5))
    for i, x in enumerate(skins): x.store(q, first=not i, steps=2 if i else 3)
    G, done = poses(m), True
    for f in wings:
        for x, b in wing(m, h, f, G): x.keep, done = (x, b, done), False; rods.append(x)
    for x in rods: x.store(h, bone=x.keep[1], first=x.keep[2])
    assert len(m.bones) <= 200                                                                                            # the game has room for no more


def fewer(m, size=(256, 256), far=.12, turn=.22, dots=4.):
    """Fewer triangles; asked in the first pose, where the points of all bones stand together (lokani.py), and written back to their bones."""
    B = poses(m)[0][0]; move = lambda v, M: (*v[:2], *map(float, M @ np.array(v[2:5])), *v[5:])
    for q in m.meshes:
        q.v = [(v[0], v[1], *map(float, B[v[0]][:3, :3] @ np.array(v[2:5]) + B[v[0]][:3, 3])) for v in q.v]; q.n = [move(n, B[n[0]][:3, :3]) for n in q.n]; lighten(q, np.array(size), far, turn, dots)
        q.v = [(v[0], v[1], *map(float, B[v[0]][:3, :3].T @ (np.array(v[2:5]) - B[v[0]][:3, 3]))) for v in q.v]; q.n = [move(n, B[n[0]][:3, :3].T) for n in q.n]; even(q)


MOUNTS = {'Rider01': uniria, 'Rider02': dinorant}
if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or MOUNTS:
        m = bmd.load(os.path.join(content, 'effect', 'model', k, k + '.bmd')); MOUNTS[k](m); print(k, [len(x.f) for x in m.meshes]); fewer(m); folder = os.path.join(out, 'effect', 'model', k); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, k + '.bmd')); print(k, 'bones', len(m.bones), [(x.file, len(x.v), len(x.f)) for x in m.meshes])
