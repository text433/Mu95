#!/usr/bin/env python3
"""mati.py <original Content> <output Content> [01 02 ...]: hair of the heroes from real locks.

The heads (player/base/HelmClass*.bmd) have hair of a few flat faces.  Locks are laid over them: each starts near the crown, runs over the old hair away from the crown
(along the gradient of the way over the surface, so it follows every old tuft to its tip) and ends as a loose point.  Its colour is the picture under it, so the hair keeps
its colour and its painted streaks; the face and the neck stay.
"""
import heapq, os, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '..'), os.path.join(HERE, '..', 'viss')]
import bmd, detail, mufiles
from lokani import Skin, unit, poses
from vieglak import even

CONTENT = ''
PLACES = ('npc/253-PotionGirlAmy', 'npc/255-LumenTheBarmaid', 'player/base', 'set/00-Bronze', 'set/03-Legendary', 'set/18-GrandSoul', 'set/21-GreatDragon', 'set/19-Divine')
ALL = (0, 0, 1, 1); FACE = (.69, .075, .83, .22); ELF = (.70, .03, .862, .22)
# head: where hair is in the picture, where it is not, the colour of hair, the crown (share of the size of the head: across, back, up), how many locks, width, lift, loose end
HEADS = {                                                                                                          # the heroes; `model` = somebody of the town
    '01': dict(hair=[(.5, .8, .85, 1)], crown=(.5, .45, .97), count=330, wide=.85, lift=.5, loose=2.6, fall=.35),
    '201': dict(hair=[(.5, .8, .85, 1)], crown=(.5, .45, .97), count=330, wide=.85, lift=.5, loose=2.6, fall=.35),
    '02': dict(hair=[(.5, 0, 1, .2)], bald=[FACE], colour=lambda c: c.max(-1) < 75, crown=(.5, .45, .9), count=230, wide=.95, lift=.45, loose=1.3),
    '202': dict(hair=[(.5, 0, 1, .2)], bald=[FACE], colour=lambda c: (c.max(-1) < 190) & (c[..., 2] < 70), crown=(.5, .45, .9), count=230, wide=.95, lift=.45, loose=1.3),
    '03': dict(hair=[(.5, 0, 1, .2)], bald=[ELF], colour=lambda c: c[..., 2] < 80, crown=(.5, .5, .99), count=330, wide=.8, lift=.4, loose=2.2, fall=.5, tail=(.55, .26, .9, .36)),
    '203': dict(hair=[(.5, 0, 1, .2), (.62, .24, .86, .41)], bald=[(.672, .03, .818, .22)], colour=lambda c: c[..., 2] < 130, crown=(.5, .5, .99), count=330, wide=.8, lift=.4, loose=2.2, fall=.8),
    '04': dict(hair=[(.5, .8, .84, 1)], colour=lambda c: c[..., 0] > c[..., 2] + 4, crown=(.5, .5, .95), count=230, wide=1.1, lift=.5, loose=1.8),
    'amy': dict(model='npc/253-PotionGirlAmy/GirlHead01', hair=[(.165, .01, .325, .26), (.685, .01, .822, .26)], bald=[(.705, .045, .80, .29)], colour=lambda c: (c.max(-1) < 175) & (c[..., 0] > c[..., 2] + 10), crown=(.5, .5, .99), count=330, wide=.8, lift=.4, loose=2., fall=.6),
    'lumen': dict(model='npc/255-LumenTheBarmaid/FemaleHead02', hair=[(.085, .01, .27, .29), (.455, .01, .655, .34)], bald=[(.125, .055, .228, .32)], colour=lambda c: c[..., 1] > c[..., 0] * .74, crown=(.5, .5, .99), count=330, wide=.8, lift=.4, loose=2., fall=.6)}


def picture(name):
    for d in PLACES:
        for f in os.listdir(os.path.join(CONTENT, d)):
            if f.lower() == os.path.splitext(name.lower())[0] + '.ozj': return np.asarray(mufiles.read(os.path.join(CONTENT, d, f)).convert('RGB'), float)


def way(P, F, roots):
    """How far every point is from the roots, walking over the faces."""
    near = [dict() for _ in P]
    for f in F:
        for i in range(3): a, b = f[i], f[(i + 1) % 3]; d = np.linalg.norm(P[a] - P[b]); near[a][b] = near[b][a] = d
    far = np.full(len(P), np.inf); heap = [(0., r) for r in roots]; far[list(roots)] = 0
    while heap:
        d, a = heapq.heappop(heap)
        if d > far[a]: continue
        for b, e in near[a].items():
            if d + e < far[b]: far[b] = d + e; heapq.heappush(heap, (d + e, b))
    return far


def pieces(F, n):
    up = list(range(n))
    def top(a):
        while up[a] != a: up[a] = up[up[a]]; a = up[a]
        return a
    for a, b, c in F: up[top(b)] = top(a); up[top(c)] = top(a)
    return np.array([top(i) for i in range(n)])


def plait(m, q, box):
    """The plait of the elf lies on an empty grey place of the picture: give it the brown of her hair."""
    B = poses(m)[0][0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1.] for v in q.v]); T = np.array([t[:2] for t in q.t]); own = [j for j, f in enumerate(q.f) if all(box[0] <= T[i][0] <= box[2] and box[1] <= T[i][1] <= box[3] for i in f[2][:3])]; z = P[[i for j in own for i in q.f[j][0][:3]]]; lo, hi = z[:, 2].min(), z[:, 2].max()
    q.t, q.f = list(q.t), list(q.f)
    for j in own:
        f = q.f[j]; p = P[list(f[0][:3])]; u = .525 + .05 * (p[:, 0] - z[:, 0].min()) / np.ptp(z[:, 0]); v = .115 - .10 * (p[:, 2] - lo) / (hi - lo); k = len(q.t); q.t += [(float(a), float(b)) for a, b in zip(u, v)]; q.f[j] = (f[0], f[1], (k, k + 1, k + 2), *f[3:])


def head(m, hair, crown, count, wide, lift, loose, bald=(), colour=None, fall=0., tail=None, seed=5, rings=6, mesh=0, round_=True, **_):
    q = m.meshes[mesh]
    if tail: plait(m, q, tail)
    im = picture(q.file); H, W = im.shape[:2]; whole = Skin(m, q); inside = lambda t, boxes: np.any([(t[..., 0] >= a) & (t[..., 0] <= c) & (t[..., 1] >= b) & (t[..., 1] <= d) for a, b, c, d in boxes], axis=0) if len(boxes) else np.zeros(t.shape[:-1], bool)
    def is_hair(t): y = inside(t, hair) & ~inside(t, bald); return y & colour(im[(t[..., 1] * H).astype(int).clip(0, H - 1), (t[..., 0] * W).astype(int).clip(0, W - 1)]) if colour else y
    s = Skin(m, q); s.cut(1.6, 5); mid = s.T.mean(1); own = is_hair(mid); F = s.F[own]; T = s.T[own]; used = np.unique(F); new = np.full(len(s.P), -1); new[used] = np.arange(len(used)); N = s.points()[used]; P, wt, F = s.P[used], s.W[used], new[F]
    uv = np.zeros((len(P), 2)); uv[F] = T; good = is_hair(uv); lo, hi = whole.P.min(0), whole.P.max(0); c = lo + (hi - lo) * crown; part = pieces(F, len(P)); roots = [np.flatnonzero(part == k)[((P[part == k] - c) ** 2).sum(1).argmin()] for k in np.unique(part)]; start = np.array([np.linalg.norm(P[r] - c) for r in roots])
    far = way(P, F, roots)
    for r, d in zip(roots, start): far[part == part[r]] += d
    # the way the hair runs: downhill from the crown, smoothed
    e1, e2 = P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]; n = np.cross(e1, e2); a2 = (n * n).sum(1, keepdims=True) + 1e-9; g = (np.cross(e2, n) * (far[F[:, 1]] - far[F[:, 0]])[:, None] + np.cross(n, e1) * (far[F[:, 2]] - far[F[:, 0]])[:, None]) / a2; D = np.zeros_like(P); [np.add.at(D, F[:, i], g * np.sqrt(a2)) for i in range(3)]
    A = np.zeros((len(P), len(P)), bool)
    for i in range(3): A[F[:, i], F[:, (i + 1) % 3]] = A[F[:, (i + 1) % 3], F[:, i]] = True
    A |= np.eye(len(P), dtype=bool); D = unit(D)
    for _ in range(3): D = unit(A @ D)
    D = D + np.array([0, 0, -fall]); D = unit(D - (D * N).sum(1, keepdims=True) * N)
    print('  hair points', len(P), 'pieces', len(roots), 'longest way', far.max().round(1))
    rng = np.random.default_rng(seed); area = np.zeros(len(P)); [np.add.at(area, F[:, i], np.sqrt(a2[:, 0])) for i in range(3)]; pick = []; apart = np.sqrt(area.sum() / 6 / count) * 1.1
    for i in rng.choice(len(P), len(P), False, p=area / area.sum()):
        if len(pick) < count and (not pick or not ((np.linalg.norm(P[pick] - P[i], axis=1) < apart) & (N[pick] @ N[i] > 0)).any()): pick.append(i)
    X, V, U, M, B = [], [], [], [], []; L = np.clip(far.max() * .38, 5, 16)
    for i in pick:
        long = L * rng.uniform(.7, 1.15); step = long / (rings - 1); p, d, j = P[i], D[i], i; w = wide * rng.uniform(.75, 1.25); at = lambda x, j0: (lambda d2: d2.argmin())(((P - x) ** 2).sum(1) + 30 * (N @ N[j0] < .0)); out = False; line = []; spare = loose * rng.uniform(.5, 1.3); last = uv[j]; run = np.array([0, .012])
        for k in range(rings):
            line.append((p, N[j], d, j, out)); n_ = p + unit(d) * step; j2 = at(n_, j); off = n_ - P[j2]; side = off - (off @ N[j2]) * N[j2]
            if out or np.linalg.norm(side) > 1.5:                                                                                                 # past the edge of the old hair: a loose end
                if spare <= 0: break
                out = True; spare -= step; d = unit(d + [0, 0, -.12]); p = n_
            else: j = j2; p = P[j] + side; d = unit(D[j] * .8 + d * .5)
        n = len(line)
        if n < 3: continue
        first = len(X); z = np.linspace(0, 1, n); up = lift * rng.uniform(.5, 1.5)
        for k, (p, o, d, j, _) in enumerate(line):
            a = unit(np.cross(d, o)); r = w * min(1, .45 + 2.2 * z[k]) * (1 - z[k] ** 2.2) ** .75 + .02; h = .05 + up * np.sin(min(z[k] * 1.25, 1) * np.pi / 2); c_ = p + o * h
            if good[j] and np.abs(uv[j] - last).max() < .07: run = .5 * run + .5 * (uv[j] - last); last = uv[j]
            elif k: last = last + (run if is_hair(last + run) else -run * .6 if is_hair(last - run * .6) else 0)                         # where the picture ends: on along its streaks
            for e in (-1, 0, 1): x = c_ + a * r * e + o * r * (.42 if e == 0 else 0); t = at(x, j); X.append(x); y = uv[t] if good[t] and np.abs(uv[t] - last).max() < .05 else last + e * np.array([.008, 0]); U.append(y if is_hair(y) else last); M.append(unit(o + a * e * .75)); B.append(int(wt[j].argmax()))
        V += [f for k in range(n - 1) for e in range(2) for b in [first + k * 3 + e] for f in ((b, b + 1, b + 4), (b, b + 4, b + 3))]
    X, V, U, M = np.array(X), np.array(V), np.array(U), np.array(M); g = np.cross(X[V[:, 1]] - X[V[:, 0]], X[V[:, 2]] - X[V[:, 0]]); flip = (g * M[V].sum(1)).sum(1) < 0; V[flip] = V[flip][:, ::-1]
    hairy = is_hair(whole.T.mean(1)); flesh = Skin(m, q, [j for j in range(len(q.f)) if not hairy[j]]); flesh.cut(3., 2) if round_ else 0; shell = Skin(m, q, [j for j in range(len(q.f)) if hairy[j]])
    locks = Skin.raw(m, q, X, V, U[V], np.zeros((len(X), 1)), M); flesh.store(q, bone=flesh.W.argmax(1)); shell.store(q, bone=shell.W.argmax(1), first=False); locks.store(q, bone=np.array(B), first=False); even(q)


if __name__ == '__main__':
    CONTENT, out = sys.argv[1:3]
    for k in sys.argv[3:] or HEADS:
        t = HEADS[k]; place = t.get('model', f'player/base/HelmClass{k}') + '.bmd'; m = bmd.load(os.path.join(CONTENT, place))
        if 'model' in t: detail.refine(m)                                                                                     # the rest of a whole figure is rounded as in every release
        a = sum(len(q.f) for q in m.meshes); head(m, **t); os.makedirs(os.path.dirname(os.path.join(out, place)), exist_ok=True); bmd.save(m, os.path.join(out, place)); print(k, a, sum(len(q.f) for q in m.meshes))
