"""sipoli.py <Content> <out Content>: the plants with a scaly bulb of Noria (Object03) and the spotted creeper (Object21).

The crown of a bulb was a square funnel with petals painted on its four sides, twice; now each funnel is a ring of bent petals with veins, in the colours
of the old picture from the foot to the tip.  The scales of the bulbs and the folds of the creeper get the relief of their own pictures (tuksnesis.py).
New picture: ownbulb.ozt, one petal.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles, tuksnesis
from apali import pieces
from ozols import find, same_mean, spread
PLACE, unit = os.path.join('map', '03-Noria', 'objects'), detail.unit
THINGS = {'Object03': {'flower2': (1.9, 6., 4, 1.8, 10., 20., .3)}, 'Object21': {'flower6': (5., 15., 4, 2.2, 13., 20., .3, 190.), 'wood03': (3., 17., 4, 1.6, 9., 18., .3)}}


def picture(folder, H=256, W=128):
    o = np.asarray(mufiles.read(find(folder, 'flower02.OZT')).convert('RGBA'), float); n = len(o); top = o[:int(n * .5)]; rows = np.array([(r[r[:, 3] > 150][:, :3].mean(0) if (r[:, 3] > 150).sum() > 3 else [np.nan] * 3) for r in top]); ok = ~np.isnan(rows[:, 0]); at = np.arange(len(rows))
    rows = np.stack([np.interp(at, at[ok], rows[ok, k]) for k in range(3)], 1); ker = np.hanning(9)[1:-1]; ker /= ker.sum(); rows = np.stack([np.convolve(np.pad(rows[:, k], 3, mode='edge'), ker, 'valid') for k in range(3)], 1)
    y, x = np.mgrid[0:H, 0:W]; u, v = 1 - (y + .5) / H, (x + .5) / W * 2 - 1                                # u: 0 the foot (below), 1 the tip
    half = np.clip(.60 + .75 * u, 0, .96) * np.clip((1 - u) / .40, 0, 1) ** .55; base = np.stack([np.interp((1 - u) * (len(rows) - 1), at, rows[:, k]) for k in range(3)], -1); mean = o[:int(n * .5)][o[:int(n * .5), :, 3] > 150][:, :3].mean(0)
    veins = .5 + .5 * np.cos(v / np.maximum(half, .2) * 5 * np.pi); fine = .5 + .5 * np.cos(v * 41 + 3 * np.sin(u * 7)); rib = np.exp(-(v / .07) ** 2)
    c = base * (.86 + .16 * veins + .07 * fine - .24 * rib - .22 * np.abs(v / np.maximum(half, .2)) ** 5)[..., None]; a = np.clip((half - np.abs(v)) * W / 2 + .5, 0, 1) * 255; c = same_mean(c, a, mean)
    c = same_mean(c * (.50 + .62 * np.clip(u, 0, 1) ** .8)[..., None], a, mean * .88)
    return spread(np.concatenate([np.clip(c, 0, 255), a[..., None]], 2))


def crown(q, B, rg):
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); V, N, T, F = [], [], [], []
    def put(bone, p, n, uv): R, o = B[bone][:3, :3], B[bone][:3, 3]; V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ unit(n)), 0, 0)); T.append(uv); return len(V) - 1
    for faces in pieces(q, P):
        ids = sorted({i for f in faces for i in f[0]}); bone = q.v[ids[0]][0]; tall = {i: q.t[t][1] for f in faces for i, t in zip(f[0], f[2])}; hi, lo = (np.array([P[i] for i in ids if (tall[i] < .25) == w]) for w in (True, False)); a, b = lo.mean(0), hi.mean(0); Z = unit(b - a)
        r0, r1, h = np.linalg.norm(lo - a, axis=1).mean(), np.linalg.norm(hi - b, axis=1).mean(), np.linalg.norm(b - a); X = unit(np.cross([0, 1., 0], Z)); Y = np.cross(Z, X); n = 9 if r1 > 24 else 7; start = rg.uniform(0, 6.3)
        for k in range(n):
            t = start + 2 * np.pi * k / n + rg.normal(0, .06); d, s = X * np.cos(t) + Y * np.sin(t), -X * np.sin(t) + Y * np.cos(t); long, flare = rg.uniform(.94, 1.16), rg.uniform(.85, 1.15); wide = np.pi * (r0 + r1) / 2 / n * 1.28; g = []
            for u in (0, .3, .6, .84, 1):
                out = r0 * .90 + (r1 - r0) * flare * (.35 * u + .75 * u ** 2.2); up = h * long * (1.12 * u - .22 * u ** 3); slope = (r1 - r0) * flare * (.35 + 1.65 * u ** 1.2); rise = h * (1.12 - .66 * u * u); n_ = unit(d * rise - Z * slope * .2)          # lit from the side as the old funnel was
                g.append([put(bone, a + d * (out - (r0 if e == 0 else 0) * .07) + Z * up + s * wide * e, n_ + s * e * .35, (.5 + e * .497, 1 - .004 - .992 * u)) for e in (-1, 0, 1)])
            for i in range(4):
                for j in (0, 1): F.extend(((x,) * 3 + (b'',)) for x in ((g[i][j], g[i][j + 1], g[i + 1][j + 1]), (g[i][j], g[i + 1][j + 1], g[i + 1][j])))
    q.v, q.n, q.t, q.f, q.file = V, N, T, F, 'ownbulb.tga'


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); mufiles.write(Image.fromarray(picture(os.path.join(content, PLACE)).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownbulb.ozt'))
    for name in THINGS:
        m = tuksnesis.make(content, name, PLACE, THINGS)
        if name == 'Object03': old = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); q = m.meshes[0]; o = old.meshes[0]; q.v, q.n, q.t, q.f = o.v, o.n, o.t, o.f; crown(q, [np.array(b) for b in detail.pose(m)], np.random.default_rng(3))
        bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f), q.tex) for q in m.meshes])
