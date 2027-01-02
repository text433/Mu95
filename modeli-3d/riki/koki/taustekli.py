"""taustekli.py <Content> <out Content> [ObjectNN ...]: the stalagmites (Object49, 50) and the tentacles (Object12, 23, 24, 25) of the Dungeon.

Stalagmites: round, with the cracks and ledges of their own picture.
Tentacles: a tentacle was a chain of stiff pieces with six or ten sides.  Now a smooth line runs through the old joints, and round rings stand on it
close together, each with a bone of its own.  The movement of those bones is worked out key by key from the old ones (the line is drawn anew through the
moved joints, the turn is shared out between them), so the tentacle bends like rubber where it used to break.  Folds come from the picture, and two rows of
suckers sit on the dark side, in the colours of the painted ones.  Sizes, places and pictures stay.
"""
import copy, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from apali import pieces
from karogs import blur
from kugis import weld
from muskuli import swell
from ozols import find
from tuksnesis import relief
PLACE, unit = os.path.join('map', '01-Dungeon', 'objects'), detail.unit
ROCKS = {'Object49': (3.6, 9., 4, 1.9, 11., 18., .3), 'Object50': (2.2, 6., 4, 1.9, 11., 18., .3)}
ARMS = {'Object12': (11., 12), 'Object23': (12., 14), 'Object24': (12., 14), 'Object25': (12., 14)}        # how close the rings stand, points round


def rock(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(m); q, = m.meshes; deep, limit, times, fine, broad, gain, sharp = ROCKS[name]
    swell(q, [np.array(b) for b in detail.pose(m)], relief(mufiles.read(find(os.path.join(content, PLACE), 'tilerock01.OZJ')), fine, broad, gain), {None: deep}, limit, times, (), sharp, tile=True); weld(q); return m


def world(m, k):
    """The bones at key k."""
    out = []
    for b in m.bones: here = detail.euler_matrix(b.act[0][0][k], b.act[0][1][k]); out.append(out[b.parent] @ here if b.parent >= 0 else here)
    return np.array(out)


def quat(R):
    w = np.sqrt(max(0, 1 + R[0, 0] + R[1, 1] + R[2, 2])) / 2
    if w > .1: return np.array([w, (R[2, 1] - R[1, 2]) / (4 * w), (R[0, 2] - R[2, 0]) / (4 * w), (R[1, 0] - R[0, 1]) / (4 * w)])
    i = int(np.argmax(np.diag(R))); j, k = (i + 1) % 3, (i + 2) % 3; s = 2 * np.sqrt(max(1e-12, 1 + R[i, i] - R[j, j] - R[k, k])); q = np.zeros(4); q[0] = (R[k, j] - R[j, k]) / s; q[i + 1] = s / 4; q[j + 1] = (R[j, i] + R[i, j]) / s; q[k + 1] = (R[k, i] + R[i, k]) / s; return q


def turn(q): w, x, y, z = q; return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def slerp(a, b, f):
    b = b if a @ b > 0 else -b; c = min(1., a @ b)
    if c > .9999: return unit(a + (b - a) * f)
    t = np.arccos(c); return (np.sin((1 - f) * t) * a + np.sin(f * t) * b) / np.sin(t)


def euler(R):
    y = np.arcsin(np.clip(-R[2, 0], -1, 1)); return np.array([np.arctan2(R[2, 1], R[2, 2]), y, np.arctan2(R[1, 0], R[0, 0])])


def rings(q, B):
    """Chains of (centre, bone, c(u) = the ring as a + b cos + c sin, v, picture) per tentacle; neighbours share a joint."""
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); out = []
    for faces in pieces(q, P):
        spots = sorted({(float(q.t[t][1]), float(q.t[t][0]), i) for f in faces for i, t in zip(f[0], f[2])}); groups = [[spots[0]]]
        for s in spots[1:]: (groups[-1].append(s) if s[0] - groups[-1][-1][0] < .08 else groups.append([s]))
        part = []
        for g in groups:
            X = np.array([P[i] for *_, i in g]); u = np.array([s[1] for s in g]) * 2 * np.pi; ids = [q.v[i][0] for *_, i in g]; bone = max(set(ids), key=ids.count); v = float(np.mean([s[0] for s in g]))
            if np.ptp(X, axis=0).max() < 1: fit = np.array([X.mean(0), [0, 0, 0], [0, 0, 0]])
            else: A = np.stack([np.ones(len(u)), np.cos(u), np.sin(u)], 1); fit = np.linalg.lstsq(A, X, rcond=None)[0]
            part.append((fit, bone, v, q.file.lower()))
        out.append(part)
    return out


def weights(C, t):
    """A smooth line through the points C: how much each one counts at place t (0..len-1)."""
    n = len(C); K = np.cumsum([0] + [max(np.linalg.norm(b - a), 1) ** .5 for a, b in zip(C, C[1:])]); i = min(int(t), n - 2); x = K[i] + (K[i + 1] - K[i]) * (t - i); W = np.eye(n)
    p = [W[i - 1] if i else 2 * W[0] - W[1], W[i], W[i + 1], W[i + 2] if i + 2 < n else 2 * W[-1] - W[-2]]; k = [K[i - 1] if i else 2 * K[0] - K[1], K[i], K[i + 1], K[i + 2] if i + 2 < n else 2 * K[-1] - K[-2]]
    mix = lambda a, b, s, e: a * (e - x) / (e - s) + b * (x - s) / (e - s); a = [mix(p[j], p[j + 1], k[j], k[j + 1]) for j in range(3)]; b = [mix(a[j], a[j + 1], k[j], k[j + 2]) for j in range(2)]; return mix(b[0], b[1], k[1], k[2])


def arms(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); near, N = ARMS[name]; keys = m.actions[0].keys; W = [world(m, k) for k in range(keys)]; back = np.linalg.inv(W[0]); old = len(m.bones)
    parts = [p for q in m.meshes for p in rings(q, W[0])]; chains = []
    while parts:                                           # put the pieces that touch each other in a row
        c = parts.pop(0); grew = True
        while grew:
            grew = False
            for i, p in enumerate(parts):
                for end, flip in ((p[0], 0), (p[-1], 1)):
                    for side in (0, 1):
                        if np.linalg.norm((c[-1] if side else c[0])[0][0] - end[0][0]) < 9 and np.linalg.norm(end[0][1]) > 4:
                            r = p[::-1] if flip else p; c = c + [None] + r if side else r[::-1] + [None] + c; parts.pop(i); grew = True; break
                    if grew: break
                if grew: break
        chains.append(c)
    H = {k: relief(mufiles.read(find(os.path.join(content, PLACE), k + '.OZJ')), 1.5, 9., 20.) for k in ('squid01', 'squid02')}; files = {q.file.lower(): (q, [], [], [], []) for q in m.meshes}
    turned = 0
    look = lambda h, u, v: h[int((v % 1) * 255.99), int((u % 1) * 255.99)]
    for chain in chains:
        segs, joints = [], []                              # the joints of the whole tentacle, and which two of them each piece runs between
        for a, b in zip(chain, chain[1:]):
            if b is None: continue
            if a is None: last = b; continue
            ia = len(joints) - 1 if joints and np.linalg.norm(joints[-1][0][0] - a[0][0]) < 9 else None
            if ia is None: joints.append(a); ia = len(joints) - 1
            joints.append(b); segs.append((ia, ia + 1, a, b))
        C = np.array([j[0][0] for j in joints]); size = np.array([np.linalg.norm(j[0][1:], axis=1).mean() for j in joints]); moved = []
        for k in range(keys): T = [W[k][j[1]] @ back[j[1]] for j in joints]; moved.append((np.array([t[:3, :3] @ c + t[:3, 3] for t, c in zip(T, C)]), [quat(t[:3, :3]) for t in T]))
        made = {}
        def bone(t):                                       # the bone of the ring at place t of the line
            key = round(t, 4)
            if key not in made:
                w = weights(C, t); i = min(int(t), len(C) - 2); pos, rot = [], []
                for X, Q in moved: pos.append(tuple(w @ X)); rot.append(tuple(euler(turn(slerp(Q[i], Q[i + 1], t - i)))))
                for k in range(1, keys): rot[k] = tuple(r + 2 * np.pi * np.round((p - r) / (2 * np.pi)) for r, p in zip(rot[k], rot[k - 1]))
                b = copy.copy(m.bones[0]); b.name, b.parent, b.act = f'Ring{len(m.bones)}', -1, [(pos, rot)]; m.bones.append(b); made[key] = (len(m.bones) - 1, w @ C)
            return made[key]
        for ia, ib, a, b in segs:
            q, V, Nn, T, F = files[a[3]]; h = H[a[3][:7]]; tip = min(np.linalg.norm(a[0][1]), np.linalg.norm(b[0][1])) < 1; steps = max(2, int(round(np.linalg.norm(C[ia] - C[ib]) / near))); S = np.linspace(0, 1, steps + 1); U = np.linspace(0, 1, N + 1); grid = []; joint = 'squid02' in a[3]
            fa, fb = a[0], b[0]; slope = [(joints[min(j + 1, len(joints) - 1)][0][1:] - joints[max(j - 1, 0)][0][1:]) / (2 if 0 < j < len(joints) - 1 else 1) for j in (ia, ib)]
            for s in S:
                f = s * s * (3 - 2 * s); ring = fa[1:] * (1 - f) + fb[1:] * f; ring = ring * (1 if not tip else np.sqrt(np.clip(1 - (s if np.linalg.norm(fb[1]) < 1 else 1 - s) ** 1.6, .0, 1)) / max(1 - f if np.linalg.norm(fb[1]) < 1 else f, .05) if min(1 - f, f) > .02 or True else 1); ring = ring if np.linalg.norm(ring[0]) > .6 else ring * 0 + .3 * unit(fa[1:] + fb[1:]); grid.append((s, ring))
            way = unit(C[ib] - C[ia]); rows, ids = [], []
            for s, ring in grid:
                t = ia + s * (ib - ia); w = weights(C, t); c = w @ C; v = a[2] * (1 - s) + b[2] * s; calm = min(1., 4 * s, 4 * (1 - s)) if joint or len(segs) > 5 else 1.; r = np.linalg.norm(ring[0]); deep = min(5., r * .17)
                rows.append([ring[0] * np.cos(2 * np.pi * u) + ring[1] * np.sin(2 * np.pi * u) for u in U]); rows[-1] = np.array([o + unit(o) * deep * look(h, u, v) * calm for o, u in zip(rows[-1], U)]); rows[-1][-1] = rows[-1][0]; ids.append((bone(t), c, v))
            X = np.array([r + c for r, (_, c, _) in zip(rows, ids)]); du = np.roll(X[:, :-1], -1, 1) - np.roll(X[:, :-1], 1, 1); dv = np.gradient(X[:, :-1], axis=0); n = unit(np.cross(du, dv)); n = n if np.sum(n * np.array(rows)[:, :-1]) > 0 else -n; base = len(V)
            for i, (r, ((no, _), c, v)) in enumerate(zip(rows, ids)):
                for j, u in enumerate(U): V.append((no, 0, *r[j])); Nn.append((no, 0, *n[i, j % N], 0, 0)); T.append((u, v))
            skin = []
            for i in range(len(rows) - 1):
                for j in range(N):
                    k = base + i * (N + 1) + j
                    for t in ((k, k + 1, k + N + 2), (k, k + N + 2, k + N + 1)):
                        x, y, z = (X[divmod(p - base, N + 1)] for p in t); g = np.cross(y - x, z - x); skin.append((t, g @ n[i, j % N], np.linalg.norm(g)))
            side = np.sign(sum(s for _, s, _ in skin)); F += [(t if side > 0 else t[::-1],) * 3 + (b'',) for t, _, big in skin if big > 1e-3]; turned += sum(s * side < 0 for _, s, _ in skin)          # all of a skin turned the same way: no holes in a fold
            if joint: continue
            for i, s in enumerate(np.arange(1, steps) / steps):           # suckers in two rows on the dark side, each on a ring
                t = ia + s * (ib - ia); no, c = bone(t); ring = grid[i + 1][1]; r = np.linalg.norm(ring, axis=1).mean(); e = unit(weights(C, min(t + .02, len(C) - 1)) @ C - weights(C, max(t - .02, 0)) @ C)
                if r < 3.5: continue
                for u in (.065, .935):
                    v = a[2] * (1 - s) + b[2] * s; o = ring[0] * np.cos(2 * np.pi * u) + ring[1] * np.sin(2 * np.pi * u); d = unit(o); o = o + d * (min(5., np.linalg.norm(ring[0]) * .17) * look(h, u, v) - .6); side = np.cross(e, d); big = min(r * .26, 5.2) * (1 + .12 * np.cos(i * 2.1)); cup = []
                    for rad, up, du_ in ((1., -.10, .125), (.92, .34, .135), (.58, .42, .140), (.30, .16, .19)):
                        cup.append([len(V) + k for k in range(7)])
                        for k in range(7): z = k * np.pi / 3; flat = e * np.cos(z) + side * np.sin(z); V.append((no, 0, *(o + flat * big * rad + d * big * up))); Nn.append((no, 0, *unit(flat * (.9 if rad > .6 else -.6) + d * (.25 + up)), 0, 0)); T.append((du_ if u < .5 else 1 - du_ - .02, v + .012 * np.cos(z)))
                    for p, w in zip(cup, cup[1:]):
                        for k in range(6): F.extend(((x,) * 3 + (b'',)) for x in ((p[k], w[k + 1], p[k + 1]), (p[k], w[k], w[k + 1])))
                    k = len(V); V.append((no, 0, *(o + d * big * .10))); Nn.append((no, 0, *d, 0, 0)); T.append((.21, v)); F.extend(((cup[-1][j], k, cup[-1][j + 1]),) * 3 + (b'',) for j in range(6))
    for q, V, Nn, T, F in files.values(): q.v, q.n, q.t, q.f = V, Nn, T, F
    print('in folds', turned); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or [*ROCKS, *ARMS]: m = (rock if name in ROCKS else arms)(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes], 'bones', len(m.bones))
