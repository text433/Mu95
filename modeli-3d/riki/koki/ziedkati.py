"""ziedkati.py <Content> <out Content>: the flowers of Noria (Object12-17) as plants: cupped heads of petals on thin stems with leaves.

A flower was a pyramid of four triangles that hung over the grass with nothing under it.  Each keeps its place, its height and its kind; the heads
have rings of petals one above the other, a raised heart, and lean a little each its own way.  The head moves with the old bone, the foot of the stem
stands still on a bone of its own, so a flower bends where it used to slide.
New picture: ownflower.ozt, the nine flowers of ziedi.py with a leaf and a stem beside them.
"""
import copy, os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import apali, bmd, detail, mufiles, ziedi
from ozols import find, spread
PLACE, SIZE, HEADS = os.path.join('map', '03-Noria', 'objects'), 512, 456
unit = detail.unit
# Kind by its cell in the picture: layers of (turn, size in the picture, [(from the middle, height)...]), points round, size of the whole.
CUP = lambda deep: [(0., .0), (.5, deep * .42), (1., deep)]
KINDS = {(1, 0): (8, 1.15, [(0, 1., [(0., 0.), (.45, .10), (.8, .38), (1., .42)]), (.4, .30, [(0., .34), (1., .16)])]),            # violet, four petals
         (0, 1): (8, 1.15, [(0, 1., [(0., 0.), (.45, .14), (.8, .46), (1., .50)]), (.4, .40, [(0., .40), (1., .22)])]),            # cream, four petals
         (2, 1): (10, 1.1, [(0, 1., CUP(.62)), (.3, .66, [(0., .12), (.6, .36), (1., .78)])]),                                     # yellow cup
         (2, 2): (12, 1.2, [(0, 1., CUP(.30)), (.26, .70, [(0., .10), (.55, .26), (1., .44)]), (0, .20, [(0., .36), (1., .20)])]),      # orange gerbera
         (0, 2): (12, 1.2, [(0, 1., CUP(.26)), (.26, .76, [(0., .08), (.5, .18), (1., .36)]), (0, .33, [(0., .44), (.6, .36), (1., .16)])]),   # daisy
         (1, 1): (11, 1.15, [(0, 1., CUP(.34)), (.28, .84, [(0., .20), (.55, .36), (1., .46)]), (.1, .66, [(0., .74), (.55, .66), (1., .40)])]),     # dahlia
         (1, 2): (9, 1.15, [(0, 1., CUP(.44)), (.35, .36, [(0., .40), (.6, .34), (1., .14)])]),                                    # pink with white
         (0, 0): (11, 1.15, [(0, 1., CUP(.30)), (.28, .86, [(0., .20), (.55, .36), (1., .42)]), (.1, .68, [(0., .80), (.55, .70), (1., .38)])])}     # orange ball
TULIP = (2, 0)


def picture(content):
    """(the picture, stem strip and leaf strip as uv boxes)"""
    folder = os.path.join(content, PLACE); old = np.asarray(mufiles.read(find(folder, 'flower.OZT')).convert('RGBA'), float); sheet = Image.fromarray(ziedi.flowers(old).round().astype(np.uint8), 'RGBA').resize((HEADS, HEADS), Image.LANCZOS)
    green = []                                            # the green of the other plants there
    for name in ('flower03.OZT', 'flower6.OZJ', 'treea01.OZT'): g = np.asarray(mufiles.read(find(folder, name)).convert('RGBA'), float).reshape(-1, 4); green.append(g[g[:, 3] > 150][:, :3].mean(0))
    green = np.mean(green, 0) * 1.08
    a = np.zeros((SIZE, SIZE, 4)); a[:HEADS, :HEADS] = np.asarray(sheet, float); w = SIZE - HEADS - 6; x0 = HEADS + 4; h = 250
    y, x = np.mgrid[0:h, 0:w]; u, v = (y + .5) / h, (x + .5) / w * 2 - 1; half = np.sin(np.pi * np.clip(u, 0, 1) ** .72) ** .8 * .94; rib = np.exp(-(v / .10) ** 2); side = .5 + .5 * np.cos((u * 9 - np.abs(v) * 1.6) * 2 * np.pi)           # the leaf, from its foot down to its tip
    c = green * (.80 + .22 * (v < 0) + .30 * rib + .12 * side - .15 * np.abs(v) + .10 * u)[..., None]; a[:h, x0:x0 + w, :3] = c; a[:h, x0:x0 + w, 3] = np.clip((half - np.abs(v)) * w * .5 + .5, 0, 1) * 255
    y, x = np.mgrid[0:h, 0:w]; v = (x + .5) / w; c = green * (.72 + .34 * np.sin(np.pi * v) + .07 * np.cos(v * 40))[..., None] * (1.06 - .30 * (y / h))[..., None]; a[SIZE - h:, x0:x0 + w, :3] = c; a[SIZE - h:, x0:x0 + w, 3] = 255
    box = lambda y0, y1: (x0 / SIZE, (x0 + w) / SIZE, y0 / SIZE, y1 / SIZE)
    return spread(np.clip(a, 0, 255)), green, box(0, h), box(SIZE - h + 3, SIZE - 3)


def make(content, name, leaf, stem):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); q, = m.meshes; rg = np.random.default_rng(int(name[-2:])); B = np.array(detail.pose(m)); keys = m.actions[0].keys
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); roots = [b for b in range(len(m.bones)) if any(v[0] == b for v in q.v)]
    slide = np.array(m.bones[0].act[0][0]); mid = (slide.max(0) + slide.min(0)) / 2 - slide[0]                 # the patch slides to and fro: its foot stands in the middle
    still = copy.deepcopy(m.bones[0]); still.name = 'Foot'; still.parent = -1; still.act = [[[[0., 0., 0.]] * keys, [[0., 0., 0.]] * keys]]; m.bones.append(still); foot = len(m.bones) - 1; B = np.concatenate([B, np.eye(3, 4)[None] if B.shape[1] == 3 else np.eye(4)[None]])
    V, N, T, F = [], [], [], []
    def put(bone, p, n, uv): R, o = B[bone][:3, :3], B[bone][:3, 3]; V.append((bone, 0, *(R.T @ (np.asarray(p) - o)))); N.append((bone, 0, *(R.T @ unit(np.asarray(n, float))), 0, 0)); T.append(tuple(uv)); return len(V) - 1
    def face(*k): F.append((k,) * 3 + (b'',))
    small = HEADS / SIZE
    for faces in apali.pieces(q, P):
        ids = sorted({i for f in faces for i in f[0]}); uv = np.array([q.t[t] for f in faces for t in f[2]]); lo, hi = uv.min(0), uv.max(0); mid_uv, half = (lo + hi) / 2, (hi - lo) / 2; kind = (int(mid_uv[0] * 3), int(mid_uv[1] * 3)); bone = q.v[ids[0]][0]
        c = (P[ids].min(0) + P[ids].max(0)) / 2; base = np.array([c[0], c[1], P[ids][:, 2].min()]); r = np.ptp(P[ids][:, 0]) / 2; turn = rg.uniform(0, 2 * np.pi); lean = np.radians(rg.uniform(4, 24)); way = rg.uniform(0, 2 * np.pi)
        Z = np.array([np.cos(way) * np.sin(lean), np.sin(way) * np.sin(lean), np.cos(lean)]); X = unit(np.cross([0, 1., 0], Z)); Y = np.cross(Z, X); W = np.stack([X, Y, Z], 1); at = lambda u: (mid_uv + np.asarray(u) * half) * small; own = rg.uniform(.88, 1.16)
        if kind == TULIP:                                 # a closed cup; the picture shows it from the side, once in front and once behind
            s, high = r * .62 * own, r * 2.0 * own; rows = [(.0, .30), (.30, .96), (.65, 1.), (1., .60)]
            for side in (0, 1):
                g = [[put(bone, base + W @ np.array([np.cos(a) * s * w, np.sin(a) * s * w, high * h]), W @ np.array([np.cos(a), np.sin(a), .9]), at((-np.cos(a - turn - side * np.pi) * .78 * max(w, .5), 1 - 2 * h))) for a in turn + side * np.pi + np.linspace(0, np.pi, 5)] for h, w in rows]
                for i in range(3):
                    for j in range(4): face(g[i][j], g[i][j + 1], g[i + 1][j + 1]); face(g[i][j], g[i + 1][j + 1], g[i + 1][j])
        else:
            n, big, layers = KINDS[kind]; R = r * big * own
            for shift, part, rings in layers:
                n = KINDS[kind][0] if part > .45 else 6                          # the eye of the flower is small
                wave = lambda i, t: R * .07 * np.cos(i * np.pi) * t ** 2             # petals lie by turns higher and lower
                last = None
                for k, (t, z) in enumerate(rings):
                    if t == 0: last = [put(bone, base + W @ np.array([0, 0, z * R]), Z, at((0, 0)))] * n; continue
                    slope = (rings[k][1] - rings[k - 1][1]) / max(t - rings[k - 1][0], .01); ring = []
                    for i in range(n):
                        a = turn + shift + 2 * np.pi * i / n; d = np.array([np.cos(a), np.sin(a)]); p = a - turn; ring.append(put(bone, base + W @ np.array([*(d * R * t * part), z * R + wave(i, t) * (part > .5)]), W @ np.array([*(-d * slope * .5), 1.]), at((np.cos(p) * t * part, np.sin(p) * t * part))))
                    for i in range(n):
                        j = (i + 1) % n
                        if last[i] == last[j]: face(last[i], ring[i], ring[j])
                        else: face(last[i], ring[i], ring[j]); face(last[i], ring[j], last[j])
                    last = ring
        # the stem: three sides, bent, from under the head into the ground; its foot stands still
        ground = np.array([base[0] + mid[0] - Z[0] * 14 + rg.normal(0, 2.5), base[1] + mid[1] - Z[1] * 14 + rg.normal(0, 2.5), -24.]); thick = r * .085 + .12; top = base + Z * .3; bend = top - Z * (top[2] - ground[2]) * .40; pts = []
        for t in (0, .50, 1): pts.append((1 - t) ** 2 * top + 2 * t * (1 - t) * bend + t * t * ground)
        x0, x1, y0, y1 = stem; last = None
        for k, p in enumerate(pts):
            b = bone if k < 2 else foot; w = thick * (1 + .5 * k / 2); ring = [put(b, p + np.array([np.cos(a), np.sin(a), 0]) * w, [np.cos(a), np.sin(a), .8], (x0 + (x1 - x0) * (j / 3), y0 + (y1 - y0) * k / 2)) for j, a in enumerate(turn + np.arange(4) * 2 * np.pi / 3)]
            if last:
                for j in range(3): face(last[j], ring[j], ring[j + 1]); face(last[j], ring[j + 1], last[j + 1])
            last = ring
        x0, x1, y0, y1 = leaf; grow = (base[2] + 0.) / 52
        for k in range(2):                # long leaves from the foot, bent outwards
            a = turn + k * 2.3 + rg.normal(0, .3); d, s = np.array([np.cos(a), np.sin(a), 0]), np.array([-np.sin(a), np.cos(a), 0]); long, wide = rg.uniform(24, 38) * grow, rg.uniform(2.0, 3.1) * grow; root = np.array([ground[0], ground[1], -2.]); rows = []
            for t in (0, .48, 1):
                out, up = long * (.10 * t + .62 * t * t), long * (1.10 * t - .42 * t * t); w = wide * (1 if t < 1 else .9); n = unit(np.array([0, 0, 1.]) - d * .5 * (1 - t) + d * .25 * t); rows.append([put(foot, root + d * out + [0, 0, up] + s * w * e + [0, 0, abs(e) * w * .35], n + s * e * .25, (x0 + (x1 - x0) * (e + 1) / 2, y0 + (y1 - y0) * t)) for e in (-1, 0, 1)])
            for i in range(2):
                for j in range(2): face(rows[i][j], rows[i][j + 1], rows[i + 1][j + 1]); face(rows[i][j], rows[i + 1][j + 1], rows[i + 1][j])
    q.v, q.n, q.t, q.f, q.file = V, N, T, F, 'ownflower.tga'
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); pic, green, leaf, stem = picture(content); mufiles.write(Image.fromarray(pic.round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownflower.ozt')); print('green', green.round())
    for k in range(12, 18): m = make(content, f'Object{k}', leaf, stem); bmd.save(m, os.path.join(folder, f'Object{k}.bmd')); print(k, [(q.file, len(q.v), len(q.f)) for q in m.meshes], len(m.bones))
