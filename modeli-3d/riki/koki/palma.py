"""palma.py <Content> <out Content>: the palm of Noria (Object28) with fronds of single leaflets and a trunk of ring on ring.

The ten fronds keep their places, bends and bones, so they move as before; each was eight flat pieces with a picture 32 points wide.  Now they
are arched across, their leaflets hang from the rib and point to its tip, and ten younger fronds fill the crown.  The trunk keeps its bark and
its lean and gets the scars of old fronds.  New picture: ownnoriapalm.ozt, two fronds side by side.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find, same_mean, spread
from paparde import curve
from apali import pieces
import ziedi
PLACE = os.path.join('map', '03-Noria', 'objects')
unit = detail.unit
rg = np.random.default_rng(28)
FAT = 52 / 190.                                              # a frond's width to its length


def picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'treea01.OZT')).convert('RGBA'), float); lit = o[o[..., 3] > 90][:, :3]; mean = lit.mean(0); order = lit[np.argsort(lit @ (.299, .587, .114))]; k = len(lit) // 5; dark, light = order[:k].mean(0), order[-k:].mean(0) * 1.1
    s = ziedi.Sheet(o)
    for half in (.25, .75):                                  # v: 0 at the trunk, 1 at the tip
        rib = lambda t: half + .008 * np.sin(t * 5 + half * 9)
        at = []
        for side in (-1, 1):
            t = .05
            while t < .975: at.append((t + rg.normal(0, .002), side)); t += .0205 - .006 * t
        for t, side in sorted(at, key=lambda q: -q[0]):       # those nearer the trunk lie over the next
            long = .5 * (np.clip((t - .02) / .22, 0, 1) ** .55) * (1 - .62 * t ** 2.2) * rg.uniform(.90, 1.04); ahead = np.radians(38 + 24 * t + rg.normal(0, 2.5)); dx, dy = side * np.cos(ahead) * long * .5, np.sin(ahead) * long * FAT; own = rg.uniform(.78, 1.18)
            dy = min(dy, .998 - t); foot = (rib(t), t); turn = np.arctan2(dy, dx); far = np.hypot(dx, dy)
            tone = lambda u, v, own=own, side=side: (dark + (light - dark) * np.clip(.30 + .42 * u + .20 * (v * side < 0) - .30 * np.exp(-(v / .22) ** 2) * 0 + .35 * np.exp(-(v / .16) ** 2), 0, 1.1)[..., None]) * own
            s.petal(foot, turn, far, .0085, lambda u: np.clip(.45 + u * 2.4, 0, 1) * np.clip((1 - u) / .55, 0, 1) ** .7, tone, .72, side * .07)
        y = s.y; on = np.clip((.0075 * (1 - .75 * y) - np.abs(s.x - rib(y))) * s.n + .5, 0, 1) * (y < .985); w = on > 0; c = (mean * .7 + light * .5) * (1.05 - .5 * np.clip((s.x - rib(y)) / .006, -1, 1))[..., None]
        s.a[w, :3] = s.a[w, :3] * (1 - on[w, None]) + c[w] * on[w, None]; s.a[w, 3] = np.maximum(s.a[w, 3], on[w] * 255)
    a = s.done(); a[..., :3] = np.clip(same_mean(a[..., :3], a[..., 3], mean), 0, 255); a[..., 3] = np.clip(a[..., 3] * 1.25, 0, 255); return spread(a)


def make(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object28.bmd')); B = np.array(detail.pose(m)); leaf = next(q for q in m.meshes if 'a01' in q.file.lower()); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in leaf.v]); uv = {v: leaf.t[t] for f in leaf.f for v, t in zip(f[0], f[2])}
    V, N, T, F = [], [], [], []; fronds = []
    def strip(G, bones, steps, arch, which, flip):
        """A frond from five rows of left, rib and right."""
        base = len(V); rows = len(G) - 1; cols = (-1, -.5, 0, .5, 1); last = np.array([0, 0, 1.])
        for j in range(steps + 1):
            t = rows * j / steps; a, b, c = (curve(G[:, k], t) for k in range(3)); ahead = curve(G[:, 1], min(t + .05, rows)) - curve(G[:, 1], max(t - .05, 0)); up = unit(np.cross(c - a, ahead)); up = up if up @ last > 0 else -up; last = up; bone = bones[int(round(t))]; R, o = B[bone][:3, :3], B[bone][:3, 3]; wide = np.linalg.norm(c - a) / 2
            for w in cols:
                side = (a if w < 0 else c) - b; p = b + side * abs(w) + up * wide * arch * (1 - 2.0 * abs(w) ** 1.6); n = unit(up + unit(side) * abs(w) * .45 + [0, 0, .55]); V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ n), 0, 0)); x = (1 - w if flip else 1 + w) / 2; T.append((which * .5 + .002 + .496 * x, .002 + .996 * j / steps))
        n = len(cols)
        for j in range(steps):
            for i in range(n - 1):
                k = base + j * n + i; out = B[N[k][0]][:3, :3] @ N[k][2:5]
                for t in ((k, k + 1, k + n + 1), (k, k + n + 1, k + n)):
                    x, y, z = (B[V[c][0]][:3] @ [*V[c][2:5], 1] for c in t); F.append((t if np.cross(y - x, z - x) @ out > 0 else t[::-1],) * 3 + (b'',))
    for faces in pieces(leaf, P):
        ids = sorted({i for f in faces for i in f[0]}); rows = sorted({round(float(uv[i][1]), 2) for i in ids}); g = [sorted((i for i in ids if round(float(uv[i][1]), 2) == r), key=lambda i: uv[i][0]) for r in rows]
        G = P[[[r[0], r[len(r) // 2], r[-1]] for r in g]]; bones = [leaf.v[r[1]][0] for r in g]; side = G[:, [0, 2]] - G[:, [1]]; G[:, [0, 2]] = G[:, [1]] + side * 1.22; G[0, [0, 2]] = G[0, [1]] + side[0] * .5; fronds.append((G, bones)); strip(G, bones, 8, .30, rg.integers(2), rg.random() < .5)
    heart = np.mean([G[0, 1] for G, _ in fronds], 0)
    for G, bones in fronds:                                  # the younger ones: shorter, steeper, turned by half a gap
        turn = rg.uniform(.42, .78); c, s = np.cos(turn), np.sin(turn); R = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.]]); g = rg.uniform(.60, .80); W = heart + (G - heart) @ R.T * [g, g, g * .8]; out = np.linalg.norm(W[:, 1, :2] - heart[:2], axis=1); W[..., 2] += out[:, None] * .42; strip(W, bones, 6, .30, rg.integers(2), rg.random() < .5)
    leaf.v, leaf.n, leaf.t, leaf.f, leaf.file = V, N, T, F, 'ownnoriapalm.tga'
    return m


def trunk(m):
    """The trunk ring on ring: every ring a little wider above than below, where the old fronds broke off."""
    B = np.array(detail.pose(m)); q = next(q for q in m.meshes if 'a02' in q.file.lower()); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); at = {}
    for f in q.f:
        for v, t in zip(f[0], f[2]): at[round(float(q.t[t][1]), 2), round(float(q.t[t][0]), 2)] = v
    rows = sorted({k[0] for k in at}, reverse=True); us = sorted({k[1] for k in at if k[0] == rows[0]}); G = np.array([[P[at[r, u]] for u in us] for r in rows[:-1]] + [[P[at[next(k for k in at if k[0] == rows[-1])]]] * len(us)]); bone = [q.v[at[r, us[1]]][0] for r in rows[:-1]] + [2]
    sides, rings = 12, 14; top = len(rows) - 1; us = np.array(us); mid = G[:, :-1].mean(1); loop = np.concatenate([G[:, -2:-1], G, G[:, 1:2]], 1); uu = np.linspace(us[0], us[-1], sides + 1); V, N, T, F = [], [], [], []
    def ring(t, grow, tilt):
        g = np.array([curve(loop[:, i], t) for i in range(loop.shape[1])]); c = curve(mid, t); d = unit(curve(mid, min(t + .1, top)) - curve(mid, max(t - .1, 0))); R, o = B[bone[int(round(t))]][:3, :3], B[bone[int(round(t))]][:3, 3]
        for u in uu:
            p = curve(g, 1 + np.interp(u, us, range(len(us)))); k = p - c; V.append((bone[int(round(t))], 0, *(R.T @ (c + k * grow - o)))); N.append((bone[int(round(t))], 0, *(R.T @ unit(unit(k - d * (k @ d)) + d * tilt)), 0, 0)); T.append((u, float(np.interp(t, range(top + 1), rows))))
    ts = np.linspace(0, top - .35, rings + 1)
    for k in range(rings): ring(ts[k], .955, .35 if k else 0); ring(ts[k] + (ts[k + 1] - ts[k]) * .80, 1.045, -.10); ring(ts[k] + (ts[k + 1] - ts[k]) * .97, 1.02, .75)
    ring(top - .05, 1, .9); n = sides + 1
    for j in range(len(V) // n - 1):
        for i in range(sides):
            k = j * n + i; pos = lambda c: B[V[c][0]][:3] @ [*V[c][2:5], 1]; out = B[N[k][0]][:3, :3] @ N[k][2:5] + B[N[k + n + 1][0]][:3, :3] @ N[k + n + 1][2:5]
            for t in ((k, k + 1, k + n + 1), (k, k + n + 1, k + n)):
                x, y, z = map(pos, t); F.append((t if np.cross(y - x, z - x) @ out > 0 else t[::-1],) * 3 + (b'',))
    q.v, q.n, q.t, q.f = V, N, T, F


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); m = make(content); trunk(m); bmd.save(m, os.path.join(folder, 'Object28.bmd'))
    mufiles.write(Image.fromarray(picture(os.path.join(content, PLACE)).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownnoriapalm.ozt')); print('Object28', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
