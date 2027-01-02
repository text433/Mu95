"""egle.py <Content> <out Content>: the fir of Lorencia (Tree11) with branches of single needles and a round trunk.

It stays the game's own tree: the same height, the same six skirts at the same places on the same
bones (so it sways as before), and the same dark colours.  A skirt of the original is one cone with a
blurred picture; here it is a ring of branches that follow that cone, each bent down at its sides.
New picture: ownfir.ozt, two branches from above, needle by needle.
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import MAP, find, same_mean, spread
LONG, WIDE, OVER = 512, 256, 3              # one branch in the picture; drawn so many times larger
SEEN = np.array([.84, .86, .98])            # more of the light tips is seen than in the original: the tree as a whole stays as dark
rg = np.random.default_rng(11)


def branch(mean, shade, light):
    """One branch from above, the stem along x: RGBA, 0..255."""
    W, H = LONG * OVER, WIDE * OVER
    im = Image.new('RGBA', (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    P = lambda x, y: (x * W, H / 2 + y * W)                 # both in parts of the length
    bow = rg.normal(0, .02)
    mid = lambda u: bow * np.sin(np.pi * u)
    twigs = []
    u = .05
    while u < .97:                                          # side twigs, by turns left and right
        reach = .262 * np.clip(u / .24, .4, 1) ** .7 * (1 - u) ** .66 + .025
        for side in (1, -1):
            a = np.radians(rg.normal(50, 7) - 16 * u); l = reach * rg.uniform(.68, 1.14)
            twigs.append((u + rg.uniform(-.008, .008), mid(u), a * side, l, 1))
        u += rg.uniform(.052, .078)
    twigs.append((.0, 0, 0, .985, 0))
    more = []
    for x, y, a, l, k in twigs:                             # and twigs on the twigs
        if k and l > .11:
            for v in np.arange(.30, .88, .19):
                for side in (1, -1): more.append((x + np.cos(a) * l * v, y + np.sin(a) * l * v, a + side * np.radians(rg.normal(40, 6)), l * .46 * (1.22 - v), 2))
    layers = [(t, .0) for t in twigs + more]
    for deepness, gain, shift in ((1, .34, .016), (0, 1., 0)):  # a dark copy lies below and shows through
        for (x, y, a, l, k), _ in sorted(layers, key=lambda q: (q[0][4] != 2, q[0][0])):
            n = int(l / .0046); wood = mean * (1.15, .95, 1.2) * gain
            end = (x + np.cos(a) * l, y + np.sin(a) * l + (mid(1) if k == 0 else 0))
            d.line([P(x, y + shift), P(end[0], end[1] + shift)], fill=(*wood.astype(int), 255), width=int((5 if k == 0 else 3) * OVER * .8))
            for i in range(n):
                t = (i + rg.random()) / n
                for side in (1, -1):
                    b = a + side * np.radians(rg.normal(40 - 22 * t, 9)); s = .0235 * rg.uniform(.7, 1.25) * (1 - .35 * t) * (.9 if k else 1.15)
                    px, py = x + np.cos(a) * l * t, y + np.sin(a) * l * t + shift
                    far = np.clip(1.10 * np.hypot(px, py * 1.5) ** 1.3 + .38 * t - .12 - (.15 if k == 2 else 0) + rg.normal(0, .13), 0, 1.15)       # dark at the trunk, lighter at the tips
                    c = (shade + (light - shade) * far) * rg.uniform(.75, 1.3) * ((1, 1, 1) if rg.random() < .8 else (.72, .92, 1.25) if rg.random() < .75 else (1.18, .96, .8)) * gain
                    tip = (px + np.cos(b) * s, py + np.sin(b) * s)
                    d.line([P(px, py), P(*tip)], fill=(*np.clip(c, 0, 255).astype(int), 255), width=int(rg.uniform(1.2, 2.0) * OVER))
    return np.asarray(im.resize((LONG, WIDE), Image.LANCZOS), float)


def picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'tree_06.OZT')).convert('RGBA'), float)
    lit = o[o[..., 3] > 100][:, :3]; mean = lit.mean(0); order = lit[np.argsort(lit @ (.299, .587, .114))]; n = len(lit)
    tones = order[:n // 3].mean(0), order[-n // 5:].mean(0)  # black at the trunk, olive at the tips, as it was
    a = np.concatenate([branch(mean, *tones), branch(mean, *tones)], 0)      # 512 x 512
    a[..., :3] = same_mean(a[..., :3], a[..., 3], mean) * SEEN
    a[..., 3] = np.clip(a[..., 3] * 1.25, 0, 255)
    return spread(a)


def make(content):
    folder = os.path.join(content, MAP)
    m = bmd.load(find(folder, 'Tree11.bmd')); B = detail.pose(m); skirts, trunk = m.meshes
    detail.SHARP, detail.RIDGE = np.cos(np.radians([95, 120])); detail.ROUND, detail.BOX = np.radians([110, 135]); detail.BULGE = .2; detail.ROUNDS = 2
    mesh = detail.Mesh(trunk, B, 700.); mesh.refine(); mesh.store()
    at = lambda v: B[v[0]][:3] @ [*v[2:5], 1]
    way = {}                                                # where the light of every point comes from
    for f in skirts.f:
        for v, n in zip(f[0], f[1]): way[v] = B[skirts.n[n][0]][:3, :3] @ skirts.n[n][2:5]
    V, N, T, F = [], [], [], []
    for s in range(6):
        ids = [s * 17 + k for k in range(17)]; C = np.array([at(skirts.v[i]) for i in ids]); bones = [skirts.v[i][0] for i in ids]
        top = C[0]; angle = lambda p: np.arctan2(p[1] - top[1], p[0] - top[0])
        ring = lambda first: sorted((angle(C[k]), k) for k in range(first, first + 8))
        inner, outer = ring(1), ring(9)
        def on(r, a):
            """Point, light and bone of a ring at an angle."""
            A = np.array([q[0] for q in r]); i = np.searchsorted(A, a) % 8; j = (i - 1) % 8
            gap = (A[i] - A[j]) % (2 * np.pi); t = ((a - A[j]) % (2 * np.pi)) / gap; p, q = r[j][1], r[i][1]
            rad = np.hypot(*(C[p] - top)[:2]) * (1 - t) + np.hypot(*(C[q] - top)[:2]) * t; z = C[p][2] * (1 - t) + C[q][2] * t
            near = p if t < .5 else q
            return np.array([top[0] + np.cos(a) * rad, top[1] + np.sin(a) * rad, z]), way[ids[p]] * (1 - t) + way[ids[q]] * t, bones[near]
        size = np.mean([np.hypot(*(C[k] - top)[:2]) for k in range(9, 17)])
        many = 10 if size > 130 else 8
        plan = [(k / many, 1.0, 0.) for k in range(many)] + [((k + .5) / many, .70, .10) for k in range(many)]      # long ones, and short ones between, a little higher
        turn = rg.uniform(0, 1)
        for part, length, lift in plan:
            a = ((part + turn / many + rg.normal(0, .012)) * 2 * np.pi + np.pi) % (2 * np.pi) - np.pi; length *= rg.uniform(.93, 1.10)
            (p1, n1, b1), (p2, n2, b2) = on(inner, a), on(outer, a)
            # along the cone: from the trunk over the inner ring to the outer one
            r1, r2 = np.hypot(*(p1 - top)[:2]), np.hypot(*(p2 - top)[:2]); reach = r2 * length
            high = lambda r: np.interp(r, [0, r1, r2, r2 * 1.3], [top[2], p1[2], p2[2], p2[2] + (p2[2] - p1[2]) * .2]) + lift * size * (1 - r / r2 * .5) + size * .04
            out = np.array([np.cos(a), np.sin(a), 0]); side = np.array([-out[1], out[0], 0]); which = rg.integers(2); flip = rg.random() < .5
            tilt = rg.normal(0, .10); base = len(V)
            for j, u in enumerate((0, .5, 1)):
                r = reach * u; centre = np.array([top[0], top[1], 0]) + out * r + [0, 0, high(r)]
                bone = bones[0] if j == 0 else b1 if j == 1 else b2; R, o = B[bone][:3, :3], B[bone][:3, 3]
                light = way[ids[0]] * (1 - u) + (n1 if u < .75 else n2) * u
                for i, w in enumerate((-1, 0, 1)):
                    half = .27 * reach; p = centre + side * w * half + np.array([0, 0, abs(w) * -.22 * half + w * tilt * half])
                    l = detail.unit(detail.unit(light) + side * w * .25)
                    V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ l), 0, 0))
                    v = (w + 1) / 2; v = 1 - v if flip else v
                    T.append((.004 + .992 * u, which * .5 + .004 + .492 * v))
            for j in range(2):
                for i in range(2):
                    q = base + j * 3 + i
                    for t in ((q, q + 1, q + 4), (q, q + 4, q + 3)):
                        x, y, z = (B[V[k][0]][:3] @ [*V[k][2:5], 1] for k in t)
                        F.append((t if np.cross(y - x, z - x)[2] > 0 else t[::-1],) * 3 + (b'',))
    skirts.v, skirts.n, skirts.t, skirts.f, skirts.file = V, N, T, F, 'ownfir.tga'
    return m, picture(folder)


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    m, needles = make(content)
    folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    bmd.save(m, os.path.join(folder, 'Tree11.bmd'))
    mufiles.write(Image.fromarray(needles.round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownfir.ozt'))
    print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
