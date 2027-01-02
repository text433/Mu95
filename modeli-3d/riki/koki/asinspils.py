"""asinspils.py <Content> <out Content> [ObjectNN ...]: the walls, stairs, blocks, chains and the drawbridge (Object37) of Blood Castle (br001, ses, wcd).

The bricks were only painted on flat walls.  Now every brick stands out by its own amount, with a worn edge, along the joints that the picture has
(LINES: the height of the joints between the courses, in 1/256 of the picture; BRICKS: where the bricks of each course end).  Sizes, places and the picture
stay.  The links of the chains (CHAINS) had four corners; now they are forged rings, each at its place and with the same light of the picture.
"""
import os, sys
import numpy as np
from shapely.affinity import translate
from shapely.geometry import Polygon, box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, mufiles, muri
from devmajas import prism, soften, tiles
from ozols import find
PLACE = os.path.join('map', '11-BloodCastle', 'objects')
LINES = [((0, 0), (256, 0)), ((0, 13), (18, 12), (64, 11), (80, 12), (112, 13), (176, 14), (200, 16), (240, 16), (256, 14)), ((0, 31), (40, 30), (80, 31), (112, 31), (150, 32), (176, 31), (208, 34), (256, 33)),
         ((0, 42), (24, 41), (48, 42), (72, 43), (84, 48), (100, 50), (160, 52), (224, 53), (244, 52), (256, 46)), ((0, 60), (60, 60), (84, 62), (112, 63), (128, 63), (160, 64), (190, 66), (210, 64), (256, 63)),
         ((0, 79), (26, 76), (64, 77), (108, 78), (128, 81), (160, 81), (176, 82), (196, 80), (256, 80)), ((0, 96), (26, 94), (64, 95), (144, 96), (208, 97), (256, 96)), ((0, 112), (40, 111), (112, 110), (160, 111), (176, 114), (192, 112), (256, 112)),
         ((0, 129), (40, 128), (64, 130), (80, 131), (96, 129), (176, 130), (256, 129)), ((0, 148), (26, 147), (144, 146), (176, 147), (256, 148)), ((0, 166), (64, 165), (100, 163), (150, 165), (176, 166), (192, 163), (256, 166)),
         ((0, 183), (64, 183), (96, 181), (128, 183), (256, 183)), ((0, 200), (48, 199), (64, 201), (112, 199), (176, 200), (256, 200)), ((0, 218), (24, 219), (64, 217), (144, 216), (160, 219), (176, 217), (256, 218)),
         ((0, 237), (64, 236), (144, 236), (192, 237), (224, 239), (256, 237)), ((0, 256), (256, 256))]
BRICKS = [(20, 66, 104, 137, 198, 242), (4, 47, 96, 155, 205), (25, 80, 129, 190, 239), (10, 47, 76, 128, 170, 216), (27, 69, 105, 155, 196, 244), (44, 96, 131, 185, 218), (13, 65, 113, 155, 201, 243), (37, 67, 98, 150, 185, 226),
          (10, 48, 115, 158, 203, 245), (28, 69, 100, 131, 154, 219), (49, 94, 110, 153, 198, 242), (23, 66, 126, 144, 174, 214), (37, 77, 111, 160, 199, 238), (23, 75, 128, 164, 217), (41, 67, 103, 137, 191, 222)]
STEPS = np.arange(-64, 321, 4)


def lines(im):
    """The joints between the courses, each moved to the darkest line near it."""
    L = np.asarray(im.convert('L').resize((256, 256)), float); L = (L + np.roll(L, 1, 1) + np.roll(L, -1, 1) + np.roll(L, 2, 1) + np.roll(L, -2, 1)) / 5; out = []
    for k, line in enumerate(LINES):
        x = np.array([STEPS % 256]).ravel(); y = np.interp(x, *zip(*line))
        if 0 < k < len(LINES) - 1:
            move = np.arange(-2, 3); cost = np.array([[L[int(np.clip(round(b + d), 0, 255)), a] + 3 * abs(d) for d in move] for a, b in zip(x % 256, y)]); best = [cost[0]]; back = []
            for c in cost[1:]: t = best[-1][None] + 4 * abs(move[:, None] - move[None]); back.append(t.argmin(1)); best.append(t.min(1) + c)
            i = [int(best[-1].argmin())]
            for b in back[::-1]: i.append(int(b[i[-1]]))
            y = y + move[i[::-1]]
        out.append(y)
    return out


def bricks(im, gap=1.25):
    """One polygon for each brick of a tile, in parts of the picture."""
    Y = lines(im); out = []
    for k, ends in enumerate(BRICKS):
        ends = [e for e in ends]; x0 = [*ends]; x1 = [*ends[1:], ends[0] + 256]
        for a, b in zip(x0, x1):
            x = np.array([a + gap, *[s for s in STEPS if a + gap + 1 < s < b - gap - 1], b - gap]); top, low = np.interp(x, STEPS, Y[k]) + gap * (k > 0), np.interp(x, STEPS, Y[k + 1]) - gap * (k < len(BRICKS) - 1)
            out.append(Polygon([*zip(x, top), *zip(x[::-1], low[::-1])]).simplify(.9).buffer(0)); s = out[-1]; out[-1] = Polygon([(u / 256, v / 256) for u, v in s.exterior.coords])
    return out


# the drawbridge (wcd): planks, the iron rim and its rivets: from u, from v, to u, to v, height, worn edge
BRIDGE = [(.016, 0, .316, 1, 4.2, 1.4), (.360, 0, .644, 1, 2.8, 1.4), (.694, 0, .858, 1, 3.8, 1.4), (.948, 0, 1, 1, 7.5, 1.4)]
RIVETS = [.015, .14, .43, .56, .857]
CHAINS = {'Object11': (14, 6), 'Object15': (22, 8), 'Object16': (20, 7)}


def links(content, name, around, sides):
    """Every piece of 16 points (a link) becomes a ring with a round section; the picture lies on it from the side, as before."""
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); own = list(range(len(P))); spot, sets = {}, {}
    def root(i):
        while own[i] != i: i = own[i]
        return i
    for i, p in enumerate(P): own[root(i)] = root(spot.setdefault(tuple(np.round(p, 1)), i))
    for f in q.f:
        for a, b in ((0, 1), (1, 2)): own[root(f[0][a])] = root(f[0][b])
    for i in range(len(P)): sets.setdefault(root(i), []).append(i)
    tv = {i: q.t[t][1] for f in q.f for i, t in zip(f[0][:3], f[2][:3])}; rings = {k: v for k, v in sets.items() if len(v) == 16}; rest = [f for f in q.f if root(f[0][0]) not in rings]; done = 0
    q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), rest
    for v in rings.values():
        p = P[v]; c = p.mean(0); _, _, A = np.linalg.svd(p - c); bone = q.v[v[0]][0]; A[0] *= 1 if sum((a - b) @ A[0] * (tv[i] - .5) for i, a, b in zip(v, p, [c] * 16)) > 0 else -1; w = (p - c) @ A.T; c = c + (w.max(0) + w.min(0)) / 2 @ A; long, wide, thick = np.ptp(w, axis=0) / 2; r = min(thick * .86, wide * .40); R = wide - r; L = max(long - wide, 0)
        t = np.linspace(0, 2 * np.pi, around + 1); x = np.cos(t) * (R * 1.0) + L * np.sign(np.round(np.cos(t), 6)) * np.minimum(1, abs(np.cos(t)) * 4); y = np.sin(t) * R; way = np.c_[np.gradient(x), np.gradient(y)]; way[0] = way[-1] = (0, 1); way /= np.linalg.norm(way, axis=1)[:, None]; out = np.c_[way[:, 1], -way[:, 0]]; k = np.arange(sides + 1) / sides * 2 * np.pi
        G = np.array([[[x[i] + out[i, 0] * np.cos(a) * r, y[i] + out[i, 1] * np.cos(a) * r, np.sin(a) * r * 1.05] for a in k] for i in range(around + 1)]); T = np.stack([(G[..., 1] / wide + 1) / 2, (G[..., 0] / long + 1) / 2], -1); N = np.array([[[out[i, 0] * np.cos(a), out[i, 1] * np.cos(a), np.sin(a)] for a in k] for i in range(around + 1)])
        Q = c + G @ A; N = N @ A; S, o = B[bone][:3, :3], B[bone][:3, 3]; b = len(q.v), len(q.n), len(q.t); W = sides + 1
        q.v += [(bone, 0, *(S.T @ (z - o))) for z in Q.reshape(-1, 3)]; q.n += [(bone, 0, *(S.T @ z), 0, 0) for z in N.reshape(-1, 3)]; q.t += [tuple(map(float, np.clip(z, .01, .99))) for z in T.reshape(-1, 2)]
        for i in range(around):
            for j in range(sides):
                for f in ((i * W + j, i * W + j + 1, i * W + W + j + 1), (i * W + j, i * W + W + j + 1, i * W + W + j)):
                    z = Q.reshape(-1, 3)[list(f)]; f = f if np.cross(z[1] - z[0], z[2] - z[0]) @ N.reshape(-1, 3)[f[0]] > 0 else f[::-1]; q.f.append((tuple(a + b[0] for a in f), tuple(a + b[1] for a in f), tuple(a + b[2] for a in f), b''))
        done += 1
    print(name, done, 'links'); return m


def make(content, name, high=(2.6, 7.2), less=1.9):
    if name in CHAINS: return links(content, name, *CHAINS[name])
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; n = 0; shapes = bricks(mufiles.read(find(os.path.join(content, PLACE), 'br001.OZJ')))
    fine = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(fine)                                                                      # bolts, chains and ribs are round as before
    for q, x in zip(m.meshes, fine.meshes): q.v, q.n, q.t, q.f = [list(a) for a in ((q.v, q.n, q.t, q.f) if q.file.lower().startswith(('br001', 'wcd')) else (x.v, x.n, x.t, x.f))]
    iron = np.array([B[v[0]][:3] @ [*v[2:5], 1] for q in m.meshes if q.file.lower().startswith('ses') for v in q.v] or [[1e6] * 3])
    for g in jumts.groups(m, B, 'br001'):
        if min(muri.wide(g)) < 9: continue
        r = jumts.Roof(g['q'], B); soften(g, B)
        for i, j in tiles(g):
            for k, s in enumerate(shapes):
                for shift in (0, -1) if s.bounds[2] > 1 else (0,):
                    if shift and i != int(np.floor(g['shape'].bounds[0])): continue                                                                     # a brick over the seam belongs to the tile where it starts
                    h = np.random.default_rng((i + shift + 50) * 7919 + (j + 50) * 104729 + k).uniform(*high); cell = translate(s, i + shift, j); b = cell.bounds; spots = np.array([[u, v, 1] for u in np.linspace(b[0], b[2], 5) for v in (b[1], b[3])]) @ g['M']
                    if np.linalg.norm(spots[:, None] - iron[None], axis=2).min() < 16: h = 1.3                                                                  # the bolts must not sink into the bricks
                    n += prism(r, g, cell, h, min(less, h * .6), flat=.6)
    for g in jumts.groups(m, B, 'wcd'):
        r = jumts.Roof(g['q'], B); long = np.linalg.norm(g['M'][0]), np.linalg.norm(g['M'][1])
        if min(muri.wide(g)) < 60: continue
        for u0, v0, u1, v1, h, e in BRIDGE: n += prism(r, g, box(u0, v0, u1, v1), h, e, flat=.6)
        up = dict(g, M=np.r_[g['M'][:2], [g['M'][2] + g['n'] * 7.5]])
        for v in RIVETS: n += prism(r, up, Polygon([(.972 + 2.6 * np.cos(a) / long[0], v + 2.6 * np.sin(a) / long[1]) for a in np.arange(8) * np.pi / 4]), 1.4, 1.1, dome=.8)
    print(name, n); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object01', 'Object02', 'Object03', 'Object04', 'Object05', 'Object18', 'Object19', 'Object20', 'Object21', 'Object24', 'Object26', 'Object35', 'Object37', *CHAINS): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
