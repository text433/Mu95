"""ozols.py <Content> <out Content>: the two oaks of Lorencia (Tree01, Tree02) with real leaves, a rounder trunk and finer bark.

It stays the game's own tree: the same size, place of every branch and clump, the same bones, so it
sways as before, and the same dark colours (every picture keeps the mean colour of the original).
New are the pictures: ownoak.ozt, leaf by leaf where the original has its clump, with four small
sprigs beside it, and ownbark.ozj; and the small sprigs stand between the big clumps, so that the
crown looks full from every side.
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
MAP = os.path.join('map', '00-Lorencia', 'objects')
SIZE, OVER = 512, 4         # of the big clump; drawn so many times larger
LEAF = .072                 # length of a leaf, as a part of the clump
rg = np.random.default_rng(7)


def find(folder, name):
    return next(os.path.join(folder, n) for n in os.listdir(folder) if n.lower() == name.lower())


def blur(a, r):
    return np.asarray(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), float)


OUTLINE = [(0, 0), (.13, .10), (.25, .28), (.29, .48), (.22, .70), (.10, .88), (0, 1.04)]      # right half, from the stem to the tip


def leaves(mask, colour, count, px, grow):
    """Leaves over the opaque part of a mask (size x size, 0..1), the far ones first -> RGBA, 0..255."""
    n = len(mask); W = n * OVER
    im = Image.new('RGBA', (W, W), (0, 0, 0, 0))
    ys, xs = np.nonzero(mask > .5)
    soft = blur(mask * 255, px * .9) / 255
    gaps = blur(rg.uniform(0, 255, mask.shape), px * .42); gaps = (gaps - gaps.mean()) / gaps.std()      # holes that let light through
    gy, gx = np.gradient(soft)
    for i in range(count):
        near = i / count                                    # 0 deep in the clump, 1 on top
        k = rg.integers(len(xs)); x, y = xs[k] + rg.random(), ys[k] + rg.random()
        if soft[int(y), int(x)] < .36 or gaps[int(y), int(x)] > 1.0 + 1.2 * max(soft[int(y), int(x)] - .6, 0): continue
        out = np.array([-gx[int(y), int(x)], -gy[int(y), int(x)]]); s = np.linalg.norm(out)
        way = np.arctan2(out[1], out[0]) if s > .004 else rg.uniform(0, 2 * np.pi)
        way = way + rg.normal(0, .75) + (.35 if np.cos(way) > 0 else -.35)     # a little down, as leaves hang
        d = np.array([np.cos(way), np.sin(way)]); p = np.array([-d[1], d[0]])
        size = px * rg.uniform(.75, 1.25) * grow; wide = rg.uniform(.75, 1.15); bow = rg.normal(0, .10)
        at = np.array([x, y]) - d * size * .5
        mid = lambda v: at + d * size * v + p * size * bow * np.sin(np.pi * v)
        half = lambda side: [tuple((mid(v) + p * side * u * wide * size) * OVER) for u, v in OUTLINE]
        line = [tuple(mid(v) * OVER) for v in (0, .25, .5, .75, 1.0)]
        c = colour[min(int(y), n - 1), min(int(x), n - 1)] * rg.uniform(.86, 1.14) * (.34 + .90 * near)
        c = c * (TINT[0] + (TINT[1] - TINT[0]) * np.clip(near + rg.normal(0, .2), 0, 1))
        if near > .12:                                       # its shadow on those below
            o = np.array([.10, .22]) * size * OVER
            box = [tuple(np.array(q) + o) for q in half(1) + half(-1)[::-1]]
            SHADOWS.append((i, box))
        light = lambda side: .86 + .30 * max(float(np.dot(p * side, (-.45, -.89))), -.6)
        for side in (1, -1):
            f = c * light(side); POLYS.append((i, half(side), tuple(int(q) for q in np.clip(f, 0, 255))))
        POLYS.append((i, line, tuple(int(q) for q in np.clip(c * 1.16, 0, 255))))
    return im


POLYS, SHADOWS, TINT = [], [], []


def paint(mask, colour, count, px, grow=1., draw=leaves):
    """-> RGBA array of the size of the mask."""
    POLYS.clear(); SHADOWS.clear()
    im = draw(mask, colour, count, px, grow); W = im.width
    shade = dict(SHADOWS)
    groups = {}
    for i, pts, c in POLYS: groups.setdefault(i, []).append((pts, c))
    step = max(len(groups) // 9, 1)
    for start in range(0, len(groups), step):               # nine layers, each with the shadow it throws on the ones before
        part = list(groups.items())[start:start + step]
        dark = Image.new('L', (W, W), 0); q = ImageDraw.Draw(dark)
        for i, _ in part:
            if i in shade: q.polygon(shade[i], fill=130)
        dark = np.asarray(dark.filter(ImageFilter.GaussianBlur(px * OVER * .07)), float)[..., None] / 255
        a = np.asarray(im, float).copy(); a[..., :3] *= 1 - dark; im = Image.fromarray(a.astype(np.uint8)); d = ImageDraw.Draw(im)
        for _, shapes in part:
            for pts, c in shapes:
                if len(pts) == 5: d.line(pts, fill=(*c, 255), width=max(int(px * OVER * .035), 1))
                else: d.polygon(pts, fill=(*c, 255))
    a = np.asarray(im, float); al = a[..., 3:] / 255; n = len(mask)
    small = lambda v: v.reshape(n, OVER, n, OVER, -1).mean((1, 3))
    rgb, al = small(a[..., :3] * al), small(al)
    return np.concatenate([rgb / np.maximum(al, 1e-3), al * 255], 2)


def spread(a):
    """Colour under the transparent parts, so that the edges of leaves have no dark rim when the picture is made smaller."""
    rgb, w = a[..., :3].copy(), (a[..., 3:] > 40).astype(float)
    have = rgb * w; out = rgb.copy(); left = w[..., 0] == 0
    for r in (1, 2, 4, 8, 16, 40):
        k = Image.fromarray((w[..., 0] * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)); k = np.asarray(k, float)[..., None] / 255
        c = np.stack([np.asarray(Image.fromarray(have[..., i].astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), float) for i in range(3)], 2)
        ok = left & (k[..., 0] > .03); out[ok] = (c / np.maximum(k, 1e-3))[ok]; left &= ~ok
    return np.concatenate([out, a[..., 3:]], 2)


def same_mean(rgb, weight, mean):
    now = (rgb * weight[..., None]).sum((0, 1)) / weight.sum()
    return np.clip(rgb * (mean / now), 0, 255)


def leaf_picture(folder, name='Tree_a.OZT', vary=.3, size=LEAF, draw=leaves, count=1350):
    o = np.asarray(mufiles.read(find(folder, name)).convert('RGBA'), float)
    mean = o[o[..., 3] > 100][:, :3].mean(0)
    big = np.asarray(Image.fromarray(o[..., 3].astype(np.uint8)).resize((SIZE, SIZE), Image.BICUBIC).filter(ImageFilter.GaussianBlur(5)), float) / 255
    w = o[..., 3:] / 255
    col = np.stack([blur(o[..., i] * w[..., 0], 2.2) for i in range(3)], 2) / np.maximum(blur(o[..., 3], 2.2)[..., None] / 255, .05)
    col = np.stack([np.asarray(Image.fromarray(np.clip(col[..., i], 0, 255).astype(np.uint8)).resize((SIZE, SIZE), Image.BICUBIC), float) for i in range(3)], 2)
    lit = o[o[..., 3] > 100][:, :3]; grey = np.array([.299, .587, .114]); order = np.argsort(lit @ grey); n = len(order)
    TINT[:] = [t / (t @ grey) * (mean @ grey) / mean for t in (lit[order[:n // 3]].mean(0), lit[order[-n // 4:]].mean(0))]     # shade is violet there, light is olive
    col = mean + (col - mean) * .8
    own = (col @ grey)[..., None] / (mean @ grey) * mean
    col = own + (col - own) * vary          # the purple dots of the small original picture would turn whole leaves grey
    px = size * SIZE
    clump = paint(big, col, count, px, draw=draw)
    sprigs = []
    yy, xx = np.mgrid[0:SIZE // 2, 0:SIZE // 2] / (SIZE / 2) - .5
    for k in range(4):                                      # small ones, of the same leaves
        r, t = np.hypot(xx, yy * 1.1), np.arctan2(yy, xx); ph = rg.uniform(0, 6.28, 3)
        m = (r < .30 + .055 * np.sin(3 * t + ph[0]) + .05 * np.sin(5 * t + ph[1]) + .03 * np.sin(8 * t + ph[2])).astype(float)
        part = col[SIZE // 4:SIZE * 3 // 4, SIZE // 4:SIZE * 3 // 4]
        sprigs.append(paint(m, part, count * 2 // 9, px, draw=draw))
    right = np.concatenate([np.concatenate(sprigs[:2], 1), np.concatenate(sprigs[2:], 1)], 0)
    a = np.concatenate([clump, right], 1)
    a[..., :3] = same_mean(a[..., :3], a[..., 3], mean)
    return spread(a)


def bark_picture(folder, sharp):
    """The original bark with its ridges lit from above, at the original's mean colour."""
    o = np.asarray(mufiles.read(find(folder, 'tree.OZJ')).convert('RGB'), float); mean = o.mean((0, 1))
    im = Image.open(sharp).convert('RGB') if sharp else Image.fromarray(o.astype(np.uint8)); a = np.asarray(im.resize((SIZE, SIZE), Image.LANCZOS), float)
    tile = np.tile(a.mean(2), (3, 3)); mid = slice(SIZE, 2 * SIZE)
    smooth = lambda r: np.asarray(Image.fromarray(np.clip(tile, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), float)
    h = (smooth(1.2) * .35 + smooth(3) * .35 + smooth(7) * .30) / 255
    gy, gx = np.gradient(h * 60); nz = 1 / np.sqrt(gx ** 2 + gy ** 2 + 1)
    light = ((gx * .55 + gy * .45 + .75) * nz)[mid, mid] / .75
    cave = np.clip(1 + (h - smooth(14) / 255)[mid, mid] * 3.2, .45, 1.25)
    a = a * (.55 + .45 * np.clip(light, .3, 1.9))[..., None] * cave[..., None]
    return same_mean(a, np.ones(a.shape[:2]), mean)


def make(content, name, leaf='ownoak.tga', bark='ownbark.jpg'):
    folder = os.path.join(content, MAP)
    m = bmd.load(find(folder, name + '.bmd')); B = detail.pose(m); trunk, crown = sorted(m.meshes, key=lambda q: q.file.lower().endswith('.tga'))
    # a trunk of four or five sides is meant to be round, so more is allowed than for other models
    detail.SHARP, detail.RIDGE = np.cos(np.radians([78, 110])); detail.ROUND, detail.BOX = np.radians([100, 130]); detail.BULGE = .2; detail.ROUNDS = 3
    mesh = detail.Mesh(trunk, B, 700.); mesh.refine(); mesh.store()
    if bark: trunk.file = bark
    at = lambda v: B[v[0]][:3] @ [*v[2:5], 1]
    quads = []
    for i in range(0, len(crown.f), 1):
        f = crown.f[i]; quads.append(f[:3])
    # two triangles each -> cards
    cards = {}
    for v, n, t in quads: cards.setdefault(min(v) // 4, set()).update(zip(v, zip(n, t)))
    V, N, T, F = [], [], [], []
    P = np.array([at(v) for v in crown.v]); centre = P.mean(0) - [0, 0, 60]
    def put(points, uvs, bone, grid, normals):
        base = len(V); R = B[bone][:3, :3]; o = B[bone][:3, 3]
        for p, t, n in zip(points, uvs, normals):
            V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ n), 0, 0)); T.append(tuple(t))
        for j in range(grid):
            for i in range(grid):
                a = base + j * (grid + 1) + i; b, c, d = a + 1, a + grid + 2, a + grid + 1
                for t in ((a, b, c), (a, c, d)):            # the front is where its light comes from
                    x, y, z = (np.array(points[q - base]) for q in t); front = np.dot(np.cross(y - x, z - x), sum(normals[q - base] for q in t)) > 0
                    F.append((t if front else t[::-1],) * 3 + (b'',))
    for key, pairs in sorted(cards.items()):
        idx = dict(pairs); corner = {}; way = {}        # its light comes from the directions of the original
        for v, (n, t) in idx.items(): corner[tuple(np.round(crown.t[t]).astype(int))] = v; way[tuple(np.round(crown.t[t]).astype(int))] = B[crown.n[n][0]][:3, :3] @ crown.n[n][2:5]
        if len(corner) < 4: print('card', key, 'left as it is'); continue
        bone = crown.v[corner[0, 0]][0]; c = {k: P[v] for k, v in corner.items()}
        wide = np.linalg.norm(c[1, 0] - c[0, 0]); high = np.linalg.norm(c[0, 1] - c[0, 0])
        nrm = detail.unit(np.cross(c[1, 0] - c[0, 0], c[0, 1] - c[0, 0])); mid = sum(c.values()) / 4
        if np.dot(nrm, mid - centre) < 0: nrm = -nrm
        over = lambda q, u, v: (1 - u) * (1 - v) * q[0, 0] + u * (1 - v) * q[1, 0] + (1 - u) * v * q[0, 1] + u * v * q[1, 1]
        pts, uvs, ns = [], [], []
        for j in range(3):                                  # the big clump, a little domed
            for i in range(3):
                u, v = i / 2, j / 2
                p = over(c, u, v)
                p = p + nrm * (.10 * min(wide, high)) * (1 - ((u - .5) ** 2 + (v - .5) ** 2) * 2.6)
                pts.append(p); uvs.append((u / 2, v)); ns.append(detail.unit(over(way, u, v)))
        put(pts, uvs, bone, 2, ns)
        for s in range(SPRIGS):                             # and small ones of other directions on it
            k = rg.integers(4); u, v = rg.uniform(.22, .78, 2)
            p = over(c, u, v) + nrm * rg.uniform(-.06, .12) * wide
            x = detail.unit(rg.normal(size=3)); y = detail.unit(np.cross(x, detail.unit(rg.normal(size=3)) + nrm * .01)); r = .25 * (wide + high) / 2 * rg.uniform(1., 1.35)
            u0, v0 = .5 + .25 * (k % 2), .5 * (k // 2)
            put([p + (-x - y) * r, p + (x - y) * r, p + (-x + y) * r, p + (x + y) * r], [(u0, v0), (u0 + .25, v0), (u0, v0 + .5), (u0 + .25, v0 + .5)], bone, 1, [detail.unit(over(way, u, v) + .35 * (a * x + b * y)) for a, b in ((-1, -1), (1, -1), (-1, 1), (1, 1))])
    crown.v, crown.n, crown.t, crown.f, crown.file = V, N, T, F, leaf
    return m


SPRIGS = 2
if __name__ == '__main__':
    content, out = sys.argv[1:3]
    sharp = os.path.join(os.path.dirname(os.path.dirname(here)), 'teksturas', MAP, 'tree.OZJ.webp')
    source = os.path.join(content, MAP); folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in ('Tree01', 'Tree02'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd'))
        print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
        if name == 'Tree01':                                # both oaks have the same leaves and bark
            leaf, bark = leaf_picture(source), bark_picture(source, sharp if os.path.exists(sharp) else None)
    mufiles.write(Image.fromarray(leaf.round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownoak.ozt'))
    mufiles.write(Image.fromarray(bark.round().astype(np.uint8)), os.path.join(folder, 'ownbark.ozj'))
