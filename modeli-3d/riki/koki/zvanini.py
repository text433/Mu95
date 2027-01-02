"""zvanini.py <Content> <out Content>: the blue bells (Object36) and the reeds (Object37) of Noria.

The bell is round with six lobes that curl outward, seams between its petals, fine veins, a yellow pistil and the same yellow spots on the same blue;
its stem bends in an arc.  The heads of the reeds are round and velvety and keep their brown that darkens downward.
New pictures: ownnoriabell.ozj (the bell; its lowest eighth is the pistil), ownnoriareed.ozj (the head of a reed).
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find, same_mean
from apali import pieces
PLACE = os.path.join('map', '03-Noria', 'objects')
unit = detail.unit
rg = np.random.default_rng(36)


class Shape:
    """A mesh built of rings of points in the reference pose."""
    def __init__(self, B): self.B, self.V, self.N, self.T, self.F = B, [], [], [], []
    def rings(self, P, N, T, bones):
        base, n = len(self.V), len(P[0])
        for p, d, t, b in zip(P, N, T, bones):
            R, o = self.B[b][:3, :3], self.B[b][:3, 3]
            for x, y, z in zip(p, d, t): self.V.append((b, 0, *(R.T @ (np.asarray(x) - o)))); self.N.append((b, 0, *(R.T @ unit(np.asarray(y))), 0, 0)); self.T.append((float(z[0]), float(z[1])))
        for j in range(len(P) - 1):
            for i in range(n - 1):
                out = np.sum([N[j][i], N[j][i + 1], N[j + 1][i], N[j + 1][i + 1]], 0); k = base + j * n + i; at = lambda c: np.asarray(P[(c - base) // n][(c - base) % n])
                for t in ((k, k + 1, k + n + 1), (k, k + n + 1, k + n)):
                    c = np.cross(at(t[1]) - at(t[0]), at(t[2]) - at(t[0]))
                    if np.linalg.norm(c) > 1e-4: self.F.append((t if c @ out > 0 else t[::-1],) * 3 + (b'',))
    def into(self, q, file=None): q.v, q.n, q.t, q.f = self.V, self.N, self.T, self.F; q.file = file or q.file


def noise(h, w, n, m): return np.asarray(Image.fromarray((rg.random((n, m)) * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC), float) / 255


def bell_picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'flower10.OZJ')).convert('RGB'), float); n = len(o); blue = o[:int(n * .75)]; calm = np.median(blue[:, int(n * .2):int(n * .8)], 1); yellow = o[-3:, n // 2 - 2:n // 2 + 2].reshape(-1, 3).mean(0); S = 256
    y = (np.arange(S) + .5)[:, None] / S; x = (np.arange(S) + .5)[None] / S; t = np.clip(y / .875, 0, 1); p = x * 6 % 1 * 2 - 1; ax = np.abs(p)          # six petals round, t: 0 at the stem, 1 at the rim
    base = np.stack([np.interp(t[:, 0], np.linspace(0, 1, len(calm)), calm[:, k]) for k in range(3)], -1)[:, None] * np.ones((1, S, 1))
    veins = (.5 + .5 * np.cos(p * 8 * np.pi + 2 * np.sin(t * 5) * p)) ** 3; k = 1 + .16 * veins * np.clip(t * 3, 0, 1) - .34 * np.exp(-((1 - ax) / .10) ** 2) + .20 * np.exp(-(ax / .07) ** 2) - .10 * ax + .10 * (noise(S, S, 60, 20) - .5) - .06 * np.clip((t - .90) / .1, 0, 1); a = base * k[..., None]
    for i in range(6):                                       # the spots
        for sx, sy, r in ((.5, .34, .020), (.30, .52, .017), (.70, .55, .019), (.5, .70, .023), (.24, .76, .014), (.77, .78, .015)):
            cx, cy = (i + sx + rg.normal(0, .03)) / 6, (sy + rg.normal(0, .02)) * .875; d = np.hypot((x - cx) * 1.6, y - cy) / r; w = np.clip((1.15 - d) * 3, 0, 1)[..., None] * .85; a = a * (1 - w) + np.array([236, 214, 92.]) * (1.1 - .25 * d[..., None].clip(0, 1)) * w
    a = np.clip(a, 0, 255); low = (y[:, 0] < .875); a[low] = same_mean(a[low], np.full(a[low].shape[:2], 255.), blue.reshape(-1, 3).mean(0)); grain = noise(S, S, 120, 120)[~low]; a[~low] = yellow * (.75 + .5 * grain)[..., None]; return np.clip(a, 0, 255)


def bell(m):
    B = np.array(detail.pose(m)); stem, cup = m.meshes; at = lambda q: np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); P, Q = at(stem), at(cup); uv = {v: stem.t[t] for f in stem.f for v, t in zip(f[0], f[2])}
    rows = [[19, 20, 21], [16, 17, 18], [0, 3, 5], [2, 1, 4], [7, 6, 8], [14, 13, 15], [9, 11, 12]]; G = np.array([[P[i] for i in r] for r in rows]); mid = G.mean(1); wide = [np.linalg.norm(g - g.mean(0), axis=1).mean() for g in G]; U = [np.array([uv[i] for i in r]).mean(0) for r in rows]; s = Shape(B); K = len(rows) - 1; ps, ns, ts, bs = [], [], [], []
    def smooth(A, t):                                        # a cubic B-spline: no knees
        i = min(int(t), K - 1); f = t - i; A = np.asarray(A, float); g = lambda j: A[j] if 0 <= j <= K else 2 * A[0] - A[1] if j < 0 else 2 * A[K] - A[K - 1]
        return (g(i - 1) * (1 - f) ** 3 + g(i) * (3 * f ** 3 - 6 * f * f + 4) + g(i + 1) * (-3 * f ** 3 + 3 * f * f + 3 * f + 1) + g(i + 2) * f ** 3) / 6
    for t in np.linspace(0, K, 15):
        c = smooth(mid, t); d = unit(smooth(mid, min(t + .1, K)) - smooth(mid, max(t - .1, 0))); e = unit(np.cross(d, [0, 1, .1])); g = np.cross(d, e); w = max(smooth(wide, t) * .9, .55); ang = np.linspace(0, 2 * np.pi, 5); r = np.array([e * np.cos(a) + g * np.sin(a) for a in ang]); u = smooth(U, t)
        ps.append(c + r * w); ns.append(r); ts.append([(u[0] + .05 * np.cos(a), u[1]) for a in ang]); bs.append(stem.v[rows[int(round(t))][0]][0])
    s.rings(ps, ns, ts, bs); s.into(stem)
    top = Q[0]; c = Q[1:7].mean(0); axis = unit(Q[14:20].mean(0) - top) ; high = (Q[14:20].mean(0) - top) @ axis; e = unit(np.cross(axis, [0, 1, 0])); g = np.cross(axis, e); rim = np.linalg.norm(Q[14:20] - Q[14:20].mean(0), axis=1).mean(); s = Shape(B); n = 18; ang = np.linspace(0, 2 * np.pi, n + 1); ps, ns, ts = [], [], []
    first = np.arctan2((Q[14] - Q[14:20].mean(0)) @ g, (Q[14] - Q[14:20].mean(0)) @ e)
    for h, w, slope in ((-.05, .01, -3), (-.01, .14, -2), (.05, .34, -1.2), (.19, .56, -.5), (.42, .66, -.15), (.68, .74, -.25), (.88, .87, -.7), (1.0, 1.0, -1.0)):
        lobe = np.cos((ang - first) * 6) * .5 + .5; far = np.clip((h - .6) / .4, 0, 1); r = np.array([e * np.cos(a) + g * np.sin(a) for a in ang]); q = top + axis * (high * (h + .12 * far * (lobe - .5)))[:, None] + r * (rim * w * (1 + .12 * far * (lobe - .6) - .035 * (1 - lobe) * (h > .1)))[:, None]
        ps.append(q); ns.append(r + axis * slope); ts.append([((a - first) / (2 * np.pi) + .5 / 6, max(h, .004) * .865) for a in ang])
    s.rings(ps, ns, ts, [2] * len(ps)); inner = top + axis * high * .45; s.rings([ps[-1], np.repeat(inner[None], n + 1, 0)], [[axis] * (n + 1)] * 2, [[(u, .80) for u, _ in ts[-1]], [(u, .5) for u, _ in ts[-1]]], [2, 2])          # the inside, seen from below
    small = np.linspace(0, 2 * np.pi, 6); r = np.array([e * np.cos(a) + g * np.sin(a) for a in small]); s.rings([top + axis * high * h + r * w for h, w in ((.5, .5), (1.02, .7), (1.12, 1.5), (1.22, .1))], [r - axis * .2, r, r, r + axis], [[(i / 5, v) for i in range(6)] for v in (.89, .92, .95, .99)], [2] * 4); s.into(cup, 'ownnoriabell.jpg')
    return m


def reeds(m, tone):
    """Each head: rings along its axis, from the foot to the tip."""
    B = np.array(detail.pose(m)); q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); import copy; heads = Shape(B); gone = []
    for faces in pieces(q, P):
        if len(faces) != 16: continue
        ids = sorted({i for f in faces for i in f[0]}, key=lambda i: P[i][2]); foot, tip = P[ids[0]], P[ids[-1]]; d = unit(tip - foot); long = np.linalg.norm(tip - foot); side = np.array([P[i] - foot - d * ((P[i] - foot) @ d) for i in ids[1:-1]]); wide = np.linalg.norm(side, axis=1).max(); low = np.mean([(P[i] - foot) @ d for i in ids[1:5]]) / long; bone = q.v[ids[len(ids) // 2]][0]; gone += faces
        e = unit(side[0]); g = np.cross(d, e); ang = np.linspace(0, 2 * np.pi, 9); r = np.array([e * np.cos(a) + g * np.sin(a) for a in ang]); prof = ((0, .10, -1), (low * .35, .38, -.5), (low * .72, .80, -.35), (low * 1.05, 1.0, -.05), (.62, 1.05, 0), (.84, 1.0, .1), (.94, .80, .7), (.985, .42, 1.5), (1.0, .05, 3))
        heads.rings([foot + d * long * h + r * wide * w for h, w, _ in prof], [r + d * s for _, _, s in prof], [[(i / 8 * 2, 1 - .996 * h - .002) for i in range(9)] for h, _, _ in prof], [bone] * len(prof))
    keep = {id(f) for f in gone}; q.f = [f for f in q.f if id(f) not in keep]; h = copy.copy(q); heads.into(h, 'ownnoriareed.jpg'); h.tex = len(m.meshes); m.meshes.append(h); return m


def reed_picture(o):
    S = 128; y = (np.arange(S) + .5)[:, None] / S; col = np.stack([np.interp(y[:, 0], np.linspace(0, 1, len(o)), o[:, k]) for k in range(3)], -1)[:, None]; dots = noise(S, S, S, S); soft = noise(S, S, 20, 30); return np.clip(col * (.70 + .42 * dots + .20 * soft)[..., None], 0, 255)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; src = os.path.join(content, PLACE); folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); save = lambda a, n: mufiles.write(Image.fromarray(a.round().astype(np.uint8), 'RGB'), os.path.join(folder, n))
    m = bell(bmd.load(find(src, 'Object36.bmd'))); bmd.save(m, os.path.join(folder, 'Object36.bmd')); save(bell_picture(src), 'ownnoriabell.ozj'); print('Object36', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
    m = bmd.load(find(src, 'Object37.bmd')); q = m.meshes[0]; pic = np.asarray(mufiles.read(find(src, 'flower2.OZJ')).convert('RGB'), float); H, W = pic.shape[:2]; P = np.array([np.array(detail.pose(m))[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); head = next(p for p in pieces(q, P) if len(p) == 16); pts = np.array([(q.t[t][0] % 1, q.t[t][1] % 1) for f in head for t in f[2]]); lo, hi = pts.min(0), pts.max(0)
    print('head', lo.round(2), hi.round(2)); o = pic[int(lo[1] * H):max(int(hi[1] * H), int(lo[1] * H) + 2), int(lo[0] * W):max(int(hi[0] * W), int(lo[0] * W) + 2)].mean(1); m = reeds(m, o); bmd.save(m, os.path.join(folder, 'Object37.bmd')); save(reed_picture(o), 'ownnoriareed.ozj'); print('Object37', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
