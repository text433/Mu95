"""meteors.py <Content> <out Content> [Fire01 Stone01 Stone02 Circle02]: the burning rock of the meteor and fire ball spells, the splinters that
fly off it, and the walls of fire of Hellfire.

The rock was a ball of 48 faces with a smeared picture of 64 dots, the splinters had 10 and 38 faces.  Now it is a rock of broken plates with lava in the
cracks between them: the same plates make the shape and the picture, so that the glow sits down in the cracks.  The flame around it is a round tube and its
picture is drawn anew as whirling gas (burvestibas.gas).  Sizes, movement and the mean tone of the old pictures stay.
The walls of Hellfire were flat orange sheets that ended at a straight edge; now flames stand on the blades of the star, high in the middle and low at the tips.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image
from scipy.spatial import ConvexHull
import bmd, mufiles, burvestibas
unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
MODELS = os.path.join('effect', 'model'); SIDE = 256
CUBE = [np.array(x, float) for x in (((0, 1, 0), (0, 0, 1), (1, 0, 0)), ((0, -1, 0), (0, 0, 1), (-1, 0, 0)), ((-1, 0, 0), (0, 0, 1), (0, 1, 0)), ((1, 0, 0), (0, 0, 1), (0, -1, 0)), ((0, 1, 0), (-1, 0, 0), (0, 0, 1)), ((0, 1, 0), (1, 0, 0), (0, 0, -1)))]


def ways(side, a, b):
    """The directions of one side of the cube; a, b from -1 to 1."""
    e = CUBE[side]; t = np.tan(np.stack([a, b], -1) * np.pi / 4); return unit(t[..., :1] * e[0] + t[..., 1:] * e[1] + e[2])


def waves(d, f, rg, n=14):
    """Unevenness in space of about f waves to a turn."""
    w = unit(rg.normal(0, 1, (n, 3))) * rg.uniform(.7, 1.4, (n, 1)) * f; p = rg.uniform(0, 6.28, n); return np.sin(d @ w.T + p).sum(-1) / np.sqrt(n / 2)


def plates(d, seed=5, n=15):
    """-> how far from the nearest crack, the direction of the plate and its number."""
    rg = np.random.default_rng(seed); s = unit(rg.normal(0, 1, (n, 3)))
    for _ in range(12): g = s[:, None] - s[None]; r = np.linalg.norm(g, axis=-1, keepdims=True) + np.eye(n)[..., None]; s = unit(s + .05 * (g / r ** 3).sum(1) / n * 4)        # spread out, but not evenly
    w = d + .075 * np.stack([waves(d, 4.5, rg) for _ in range(3)], -1) + .022 * np.stack([waves(d, 17, rg) for _ in range(3)], -1); c = np.sort(np.linalg.norm(w[..., None, :] - s, axis=-1), -1); k = np.linalg.norm(w[..., None, :] - s, axis=-1).argmin(-1); return c[..., 1] - c[..., 0], s[k], k


def height(d, seed=5):
    """How far out the rock reaches, about 1."""
    c, s, k = plates(d, seed); rg = np.random.default_rng(seed + 1); off = rg.uniform(-.065, .065, 64)[k]; flat = .965 / np.clip((d * unit(s + .22 * rg.normal(0, 1, (64, 3))[k])).sum(-1), .78, 1); return (.35 + .65 * flat) * (1 + off) * (1 - .17 * np.exp(-(c / .10) ** 2)) * (1 + .012 * waves(d, 11, rg)) - .02


def picture(old):
    """The six sides of the rock, 3 x 2."""
    t = (np.arange(SIDE) + .5) / SIDE * 2 - 1; t = t * 1.03; out = np.zeros((SIDE * 2, SIDE * 3, 3)); L = burvestibas.light(old); hot = old.max(-1) - old.min(-1) > .25; coal = old[~hot].mean(0)
    for i in range(6):
        a, b = np.meshgrid(t, t); d = ways(i, a, b); rg = np.random.default_rng(77); c, s, k = plates(d); wide = .062 * np.exp(.60 * waves(d, 3.2, rg)); fine = sum(waves(d, f, rg) / f ** .45 for f in (9, 19, 40, 80, 160)) * .55
        vein = np.abs(waves(d + .05 * np.stack([waves(d, 8, rg) for _ in range(3)], -1), 7.5, rg)) + .02; vein = np.exp(-(vein / .045) ** 2) * np.clip(waves(d, 3, rg) + .1, 0, 1)        # thin side cracks, only here and there
        h = height(d); up_ = height(ways(i, a, b + .012)) - height(ways(i, a, b - .012)) + .5 * (height(ways(i, a + .012, b)) - height(ways(i, a - .012, b)))
        grit = np.abs(waves(d, 26, rg)) + .6 * np.abs(waves(d, 60, rg)); rock = .55 * coal * (np.exp(.60 * fine) * (.55 + .55 * np.clip(grit, 0, 1.6)) * (1 + rg.uniform(-.28, .28, 64)[k]) * np.clip(1 + 9 * up_, .35, 2.1) * (1 - .75 * np.exp(-(c / .055) ** 2)))[..., None]
        glow = np.clip(np.exp(-(c / wide) ** 2) * (1 + .22 * fine) + .62 * vein, 0, 1.25); halo = .26 * np.exp(-c / .12)
        x = np.clip(glow, 0, 1); fire = np.stack([np.clip(1.9 * x, 0, 1), np.clip(1.25 * x ** 1.9, 0, .92), np.clip(.75 * x ** 5, 0, .55)], -1); y, z = divmod(i, 3); out[y * SIDE:(y + 1) * SIDE, z * SIDE:(z + 1) * SIDE] = np.clip(rock * (1 - x[..., None]) + fire + halo[..., None] * np.array([.75, .16, .03]), 0, 1)
    return out


def ball(q, bone, reach, mid, k, seed, size=1.):
    """The rock into the mesh: k x k squares to a side of the cube; reach: how far the old outline goes in a direction."""
    q.v, q.n, q.t, q.f = [], [], [], []; e = 1e-3; g = np.linspace(-1, 1, k + 1); P = lambda i, a, b: mid + ways(i, a, b) * (height(ways(i, a, b), seed) * reach(ways(i, a, b)) * size)[..., None]
    for i in range(6):
        a, b = np.meshgrid(g, g); X = P(i, a, b); N = unit(np.cross(P(i, a + .05, b) - P(i, a - .05, b), P(i, a, b + .05) - P(i, a, b - .05))); D = ways(i, a, b); k_ = np.exp(-(plates(D, seed)[0] / .07) ** 2)[..., None]; N = unit(N * (1 - .8 * k_) + D * .8 * k_); start = len(q.v); y, z = divmod(i, 3)          # the lava is not darkened by the walls of its crack
        for p, n, u, v in zip(X.reshape(-1, 3), N.reshape(-1, 3), a.ravel(), b.ravel()): q.v.append((bone, 0, *p)); q.n.append((bone, 0, *n, 0, 0)); q.t.append(((z + .5 + u / 2.06) / 3, (y + .5 + v / 2.06) / 2))
        for r in range(k):
            for s in range(k):
                o = start + r * (k + 1) + s; A, B, C, D = o, o + 1, o + k + 2, o + k + 1
                for f in (((A, B, C), (A, C, D)) if np.linalg.norm(X[r, s] - X[r + 1, s + 1]) < np.linalg.norm(X[r, s + 1] - X[r + 1, s]) else ((A, B, D), (B, C, D))): q.f.append((f, f, f, b''))


def outline(X):
    H = ConvexHull(np.unique(np.round(X, 2), axis=0)); mid = np.unique(X, axis=0).mean(0); n, o = H.equations[:, :3], -(H.equations[:, 3] + H.equations[:, :3] @ mid)
    def reach(d): c = d @ n.T; return np.where(c > 1e-6, o / np.maximum(c, 1e-6), 1e9).min(-1)
    return mid, reach


def tube(q):
    """The flame: the same tube, but round, and its picture once around as before."""
    V = np.array([v[2:5] for v in q.v]); uv = {}; bone = q.v[0][0]
    for f in q.f:
        for i, t in zip(f[0][:3], f[2][:3]): uv.setdefault(i, []).append(q.t[t][:2])
    z = np.round(V[:, 2], 0); levels = np.array(sorted(set(z))); mid = V[:, :2].mean(0); r = np.array([np.linalg.norm(V[z == l, :2] - mid, axis=1).mean() for l in levels]); v = np.array([np.mean([t[1] for i in np.where(z == l)[0] for t in uv[i]]) for l in levels]); return bone, mid, levels, r, v


def flame(q, sides=18, rings=14):
    bone, mid, levels, r, v = tube(q); z = np.linspace(levels[0], levels[-1], rings + 1); R = np.interp(z, levels, r) * (1 - .30 * np.clip(1 - (z - z[0]) / (.22 * np.ptp(z)), 0, 1) ** 2)          # drawn in a little under the rock
    t = np.interp(z, levels, v); q.v, q.n, q.t, q.f = [], [], [], []
    for j in range(rings + 1):
        for i in range(sides + 1): a = 2 * np.pi * i / sides; d = np.array([np.cos(a), np.sin(a), 0]); q.v.append((bone, 0, *(mid + d[:2] * R[j] * (1 + .05 * np.sin(3 * a + j * .9) * (j / rings))), z[j])); q.n.append((bone, 0, *d, 0, 0)); q.t.append((i / sides, t[j]))
    for j in range(rings):
        for i in range(sides): A = j * (sides + 1) + i; B, C, D = A + 1, A + sides + 2, A + sides + 1; q.f += [((A, B, C), (A, B, C), (A, B, C), b''), ((A, C, D), (A, C, D), (A, C, D), b'')]


def fire(old):
    """The flame picture: as gas, going once around without a seam."""
    h = len(old); tall = np.concatenate([np.zeros_like(old), old, np.repeat(old[-1:], h // 2, 0), np.zeros_like(old[:h // 2])]); g = burvestibas.gas(tall, 512, 41, far=.09, lo=2, hi=7, grain=(5, 90), threads=1.05, hold=.25, core=.45, around=True)[512:1024]
    return burvestibas.same(g * np.clip(np.arange(512, 0, -1) / 90, 0, 1)[:, None, None] ** 1.5, old)          # no bright rim where the tube ends


def wall(old):
    """The flames on the walls; the game moves the picture along them, so it has no seam."""
    n = 64; rg = np.random.default_rng(8); f = burvestibas.nd.gaussian_filter1d; u, y = np.meshgrid(np.arange(n), 1 - (np.arange(n // 2) + .5) / (n // 2)); a = f(rg.normal(0, 1, n), 3.2, mode='wrap'); b = f(rg.normal(0, 1, n), 1.2, mode='wrap'); high = .36 * np.exp(.55 * a / a.std() * .6 + .30 * b / b.std() * .6); L = np.exp(-(y / high) ** 1.5) * np.clip((1 - y) / .12, 0, 1)
    src = L[..., None] * np.stack([np.ones_like(L), .33 + .11 * L ** 2, .10 + .06 * L ** 4], -1); h = n // 2; tall = np.concatenate([np.zeros_like(src), src, np.repeat(src[-1:], h, 0)])          # half as high, so that the flames are drawn out upwards
    g = burvestibas.gas(tall, 512, 52, far=.075, lo=2, hi=7, grain=(5, 60), threads=.50, hold=.30, core=.75, cut=.04, around=True)[256:512]; g = np.clip(burvestibas.nd.zoom(g, (2, 1, 1), order=3, mode='nearest', grid_mode=True), 0, 1); return burvestibas.same(g * np.clip(np.arange(512) / 40, 0, 1)[:, None, None], old)


def lower(q, tip=.30):
    """The walls go down towards the tips of the star instead of ending at a straight edge."""
    V = np.array([v[2:5] for v in q.v]); far = np.linalg.norm(V[:, :2] - V[:, :2].mean(0), axis=1); k = np.clip((far - far.min()) / np.ptp(far), 0, 1); top = V[:, 2].max()
    q.v = [(*v[:2], v[2], v[3], v[4] * (1 - (1 - tip) * a ** 1.3)) if v[4] > top * .9 else v for v, a in zip(q.v, k)]


def put(image, folder, name): mufiles.write(Image.fromarray(np.uint8(np.clip(image, 0, 1) * 255 + .5)), os.path.join(folder, name))


def make(content, out, name):
    src = os.path.join(content, MODELS, name); m = bmd.load(os.path.join(src, name + '.bmd')); d = os.path.join(out, MODELS, name); os.makedirs(d, exist_ok=True); read = lambda f: np.asarray(mufiles.read(os.path.join(content, MODELS, 'Fire01', f)).convert('RGB'), float) / 255
    if name == 'Circle02': old = np.asarray(mufiles.read(os.path.join(src, 'Magic_a02.ozj')).convert('RGB'), float) / 255; p = wall(old); print('wall tone', old.mean().round(3), p.mean().round(3)); put(p, d, 'ownhell.ozj'); m.meshes[0].file = 'ownhell.jpg'; lower(m.meshes[0]); bmd.save(m, os.path.join(d, name + '.bmd')); return
    q = m.meshes[0]; X = np.array([v[2:5] for v in q.v]); mid, reach = outline(X); ball(q, q.v[0][0], reach, mid, {'Fire01': 11, 'Stone02': 6}.get(name, 5), {'Fire01': 5, 'Stone02': 5}.get(name, 5), 1.04); q.file = 'ownlava.jpg'
    if name == 'Fire01':
        old = read('Fire02.ozj'); p = picture(old); print('lava tone', old.mean().round(3), p.mean().round(3)); put(p, d, 'ownlava.ozj'); flame(m.meshes[1]); m.meshes[1].file = 'ownflame.jpg'; old = read('Fire01.ozj'); p = fire(old); print('flame tone', old.mean().round(3), p.mean().round(3)); put(p, d, 'ownflame.ozj')
    bmd.save(m, os.path.join(d, name + '.bmd')); print(name, [len(q.f) for q in m.meshes])


if __name__ == '__main__':
    for name in sys.argv[3:] or ('Fire01', 'Stone01', 'Stone02', 'Circle02'): make(*sys.argv[1:3], name)
