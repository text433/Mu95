"""sniegegle.py <Content> <out Content>: the snowy firs of Devias (Object01 and the smaller Object76) with boughs of single needles under lumps of snow.

The tree keeps its height, its trunk and its thirteen boughs at the same places on the same bones, so it sways as before, and its colours: almost
black needles, blue-white snow.  A bough was one bent sheet with a blurred picture of both.  Here the needles are one sheet and the snow is another
that lies above it, and a smaller bough grows beside each large one.
New picture: ownsnowfir.ozt, above the needles of a bough and below the snow that lies on it.
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find, same_mean, spread
PLACE = os.path.join('map', '02-Devias', 'objects'); LONG, WIDE, OVER = 512, 256, 3
unit = detail.unit
rg = np.random.default_rng(21)


def twigs():
    """A bough from above, the stem along x from 0 to 1, as (x, y, angle, length, kind)."""
    bow = rg.normal(0, .02); mid = lambda u: bow * np.sin(np.pi * u); out, u = [(0, 0, 0, .96, 0)], .03
    while u < .90:
        reach = .50 * np.clip(u / .20, .5, 1) ** .7 * (1 - u) ** .55 + .05
        for side in (1, -1): out.append((u + rg.uniform(-.01, .01), mid(u), side * np.radians(rg.normal(48, 9) - 22 * u), reach * rg.uniform(.5, 1.25), 1))
        u += rg.uniform(.075, .125)
    for x, y, a, l, k in list(out):
        if k and l > .10:
            for v in np.arange(.24, .92, .17):
                for side in (1, -1): out.append((x + np.cos(a) * l * v, y + np.sin(a) * l * v, a + side * np.radians(rg.normal(42, 7)), l * .36 * (1.3 - v), 2))
    return [(x, y, a, max(min(l, (.965 - x) / max(np.cos(a), .2)) if k else l, .02), k) for x, y, a, l, k in out if x < .95]


def bough(dark, light, snow, shade):
    """(needles, snow): two pictures of the same bough, RGBA 0..255."""
    W, H = LONG * OVER, WIDE * OVER; P = lambda x, y: (x * W, H / 2 + y * H)        # y from -.5 to .5
    needles = Image.new('RGBA', (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(needles)
    T = twigs(); ink = lambda c: (*np.clip(c, 0, 255).astype(int), 255)
    for x, y, a, l, k in sorted(T, key=lambda q: -q[4]):
        d.line([P(x, y), P(x + np.cos(a) * l, y + np.sin(a) * l)], fill=ink(dark * 1.2), width=int((6 if k == 0 else 3) * OVER * .8)); n = int(l / .0058)
        for i in range(n):
            t = (i + rg.random()) / n
            for side in (1, -1):
                b = a + side * np.radians(rg.normal(42 - 20 * t, 10)); s = .021 * rg.uniform(.6, 1.3) * (1 - .3 * t); px, py = x + np.cos(a) * l * t, y + np.sin(a) * l * t; c = dark + (light - dark) * np.clip(rg.normal(-.05 + .55 * np.hypot(px, py), .36), -.2, 1.5)
                d.line([P(px, py), P(px + np.cos(b) * s, py + np.sin(b) * s)], fill=ink(c), width=int(rg.uniform(1.3, 2.2) * OVER))
    spots = []
    for x, y, a, l, k in T:                     # the snow lies where the twigs are close together, and thins out towards their tips
        for t in np.arange(.0, 1, .016 / max(l, .05)):
            px, py = x + np.cos(a) * l * t, y + np.sin(a) * l * t; far = np.hypot((px - .30) / .56, py / .27); keep = .88 - .66 * far ** 1.4 - (.35 if k == 2 else 0) - .35 * t ** 2; px += rg.normal(0, .004); py += rg.normal(0, .006)
            if rg.random() < keep: spots.append((px, py, .0165 * rg.uniform(.45, 1.5) * np.clip(1.3 - .5 * far, .4, 1.25)))
    heap = Image.new('L', (W, H), 0); h = ImageDraw.Draw(heap)
    for px, py, r in spots: h.ellipse([*P(px - r, py - r), *P(px + r, py + r)], fill=255)
    small = lambda im, blur=0: np.asarray((im.filter(ImageFilter.GaussianBlur(blur)) if blur else im).resize((LONG, WIDE), Image.LANCZOS), float)
    a, near, wide = small(needles), small(heap, 2.5 * OVER) / 255, small(heap, 8 * OVER) / 255; rough = np.asarray(Image.fromarray((rg.random((WIDE // 3, LONG // 3)) * 255).astype(np.uint8)).resize((LONG, WIDE), Image.BICUBIC), float) / 255 - .5
    high = near * .6 + wide * .8 + rough * .10; dy, dx = np.gradient(high); light_ = np.clip(.62 - 9 * dx - 5 * dy + .5 * (wide - .5), 0, 1.15)     # lumps with a lit and a shaded side
    b = np.concatenate([shade + (snow * 1.02 - shade) * light_[..., None], np.clip((near + rough * .3 - .33) * 3.2, 0, 1)[..., None] * 255], 2)
    under = np.clip(np.roll(near, 5, 0) * 1.3, 0, 1)[..., None]; a[..., :3] *= 1 - .35 * under          # the snow shades the needles under it
    return a, b


def picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'stree.OZT')).convert('RGBA'), float); lit = o[o[..., 3] > 110][:, :3]; grey = lit @ (.299, .587, .114); order = lit[np.argsort(grey)]; n = len(lit)
    dark, light, shade, snow = order[:n // 6].mean(0), order[n // 4:n * 2 // 5].mean(0) * [1.06, 1.04, .86], order[n // 2:n * 2 // 3].mean(0), order[-n // 4:].mean(0); a, b = bough(dark, light, snow, shade)
    return spread(np.concatenate([np.minimum(a, 255), np.clip(b, 0, 255)], 0)), lit.mean(0)


def make(content, name='Object01'):
    folder = os.path.join(content, PLACE); m = bmd.load(find(folder, name + '.bmd')); B = np.array(detail.pose(m)); trunk, sheets = m.meshes
    detail.SHARP, detail.RIDGE = np.cos(np.radians([95, 120])); detail.ROUND, detail.BOX = np.radians([110, 135]); detail.BULGE = .2; mesh = detail.Mesh(trunk, B, 570.); mesh.refine(); mesh.store()
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in sheets.v]); light = {v: B[sheets.n[n][0]][:3, :3] @ sheets.n[n][2:5] for f in sheets.f for v, n in zip(f[0], f[1])}; uv = {v: sheets.t[t] for f in sheets.f for v, t in zip(f[0], f[2])}
    import apali
    V, N, T, F = [], [], [], []; L = lambda s: np.array([2 * (s - .5) * (s - 1), 4 * s * (1 - s), 2 * s * (s - .5)])       # a smooth sheet through three points
    def lay(G, M, bones, lift, part, size=1., steps=5):
        """One sheet over the 3 x 3 points G; part 0 = needles, 1 = snow."""
        base = len(V); S = np.linspace(0, 1, steps)
        at = lambda u, v: np.einsum('i,j,ijk', L(u), L(v), G)
        for u in S:
            for v in S:
                e = .01; n = unit(np.cross(at(u + e, v) - at(u - e, v), at(u, v + e) - at(u, v - e))); n = n if n[2] > 0 else -n; rise = lift * (1 - (2 * v - 1) ** 2 * .6) * min(1, 2.2 * u + .35, 2.6 * (1 - u) + .1)
                p = at(u, v) + n * rise; i, j = int(round(u * 2)), int(round(v * 2)); b = bones[i][j]; R, o = B[b][:3, :3], B[b][:3, 3]; q = unit(np.einsum('i,j,ijk', L(u), L(v), M))
                V.append((b, 0, *(R.T @ (p - o)))); N.append((b, 0, *(R.T @ q), 0, 0)); T.append((.003 + .994 * u, part * .5 + .004 + .492 * v))
        for i in range(steps - 1):
            for j in range(steps - 1):
                k = base + i * steps + j
                for t in ((k, k + 1, k + steps + 1), (k, k + steps + 1, k + steps)):
                    x, y, z = (B[V[h][0]][:3] @ [*V[h][2:5], 1] for h in t); F.append((t if np.cross(y - x, z - x)[2] > 0 else t[::-1],) * 3 + (b'',))
    for faces in apali.pieces(sheets, P):
        ids = sorted({i for f in faces for i in f[0]}); us, vs = (np.array([uv[i][k] for i in ids]) for k in (0, 1)); order = np.argsort(us); g = [sorted((ids[k] for k in order[r:r + 3]), key=lambda i: uv[i][1]) for r in (0, 3, 6)]
        G = np.array([[P[i] for i in r] for r in g]); M = np.array([[light[i] for i in r] for r in g]); bones = [[sheets.v[i][0] for i in r] for r in g]; size = np.linalg.norm(G[2, 1] - G[0, 1])
        lay(G, M, bones, 0, 0); lay(G, M, bones, size * .045, 1)
        a = np.radians(rg.choice((-1, 1)) * rg.uniform(32, 46)); k = rg.uniform(.62, .78); foot = G[0, 1]; R = np.array([[np.cos(a), -np.sin(a), 0], [np.sin(a), np.cos(a), 0], [0, 0, 1]]); G2 = foot + (G - foot) @ R.T * k - [0, 0, size * .07]; M2 = M @ R.T
        lay(G2, M2, bones, 0, 0, steps=4); lay(G2, M2, bones, size * .04, 1, steps=4)
    sheets.v, sheets.n, sheets.t, sheets.f, sheets.file = V, N, T, F, 'ownsnowfir.tga'
    return m, picture(folder)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); m = make(content, 'Object76')[0]; bmd.save(m, os.path.join(folder, 'Object76.bmd')); rg = np.random.default_rng(21); m, (pic, mean) = make(content); bmd.save(m, os.path.join(folder, 'Object01.bmd'))
    mufiles.write(Image.fromarray(pic.round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownsnowfir.ozt')); k = pic[..., 3] > 110; print([(q.file, len(q.v), len(q.f)) for q in m.meshes], 'mean of the old', mean.round(), 'new', pic[k][:, :3].mean(0).round(), 'cover', k[:WIDE].mean().round(2), k[WIDE:].mean().round(2))
