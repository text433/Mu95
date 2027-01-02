"""devmajas.py <Content> <out Content>: the houses of Devias (walls Object77, Object78, Object79, the beam Object80, roofs Object82, Object83)
and the doors of Devias (Object21, Object89).

The walls were flat planes with boards, iron and stones painted on them.  Now every board is a board, the iron frame stands over them with a worn
edge, every rivet has a head, and every stone of the foot of the wall is cut out of the picture along its own joints and stands out by itself.
The roofs are of single shingles, as in Lorencia, with bent ones on the corner, and the snow on top is a soft heap.  Each part keeps its own piece
of the game's picture, so the colours and the seams between the pieces of a house do not change.
"""
import heapq, os, sys
import shapely
import numpy as np
from shapely.affinity import translate
from shapely.geometry import Point, Polygon, box
from shapely.ops import unary_union
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, mufiles, muri
from ozols import find
from karogs import blur
PLACE = os.path.join('map', '02-Devias', 'objects')
unit = detail.unit
K = .62             # the tables below are in thousandths of the picture, those of jumts.py in parts of 620
SHINGLES = [(a * K, b * K, tuple(s * K for s in seams)) for a, b, seams in (
    (-12, 140, (70, 222, 500, 822)), (150, 345, (5, 250, 393, 628, 760)), (355, 556, (133, 300, 418, 610, 770, 925)), (565, 772, (85, 243, 402, 670, 905)), (783, 984, (72, 265, 450, 540, 790, 945)))]
SEAMS = [50, 101, 148, 194, 236, 275, 331, 382, 428]                    # between the boards, in parts of 490, as all of this picture
FRAME = [(-4, 0, 494, 37), (-4, 376, 494, 410), (-4, 412, 494, 454), (-4, 456, 494, 490), (-27, 37, 27, 376)]
RIVETS = [(x, y) for y in (15, 390, 467) for x in (40, 197, 293, 450)] + [(x, y) for x in (14, 477) for y in (57, 173, 245, 363)]


def gauss(r): x = np.arange(-int(3 * r), int(3 * r) + 1); g = np.exp(-(x / r) ** 2 / 2); return g / g.sum()


def cut_stones(picture, pad=34):
    """The stones of a picture of a rough wall, as outlines: water is poured in from the bright middle of every stone until it meets in the joints."""
    L = np.pad(np.asarray(picture.convert('L'), float), pad, 'wrap'); D = blur(L, gauss(.8)) - blur(L, gauss(9)); D /= D.std(); hill = -blur(D, gauss(1.1)); soft = -blur(D, gauss(2.7)); S = L.shape[0]; mark = np.zeros((S, S), int); heap = []; count = 0
    for y in range(3, S - 3):
        for x in range(3, S - 3):
            if soft[y, x] == soft[y - 3:y + 4, x - 3:x + 4].min() and soft[y, x] < -.02: count += 1; mark[y, x] = count; heapq.heappush(heap, (hill[y, x], y, x))
    wall = {}
    while heap:
        h, y, x = heapq.heappop(heap)
        for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)):
            a, b = y + dy, x + dx
            if not (0 <= a < S and 0 <= b < S): continue
            if not mark[a, b]: mark[a, b] = mark[y, x]; heapq.heappush(heap, (max(h, hill[a, b]), a, b))
            elif mark[a, b] != mark[y, x]: wall.setdefault(tuple(sorted((mark[a, b], mark[y, x]))), {})[(a, b)] = max(hill[a, b], hill[y, x])
    top = {k: -soft[mark == k].min() for k in range(1, count + 1)}; root = list(range(count + 1))
    def of(k):
        while root[k] != k: k = root[k]
        return k
    for (a, b), line in sorted(wall.items(), key=lambda w: np.mean(list(w[1].values()))):      # no real joint between the two: one stone
        u, v = of(a), of(b); size = [np.sum([(mark == k).sum() for k in range(1, count + 1) if of(k) == w]) for w in (u, v)]
        if u != v and (np.mean(list(line.values())) < -.12 and sum(size) < 900 or min(size) < 26): root[u] = v
    label = np.array([of(k) for k in range(count + 1)])[mark]; out = []
    for k in np.unique(label):
        ys, xs = np.nonzero(label == k); cy, cx = ys.mean() - pad, xs.mean() - pad
        if not (0 <= cy < S - 2 * pad and 0 <= cx < S - 2 * pad): continue
        s = unary_union([box(x, y, x + 1, y + 1) for y, x in zip(ys, xs)]).buffer(1.2).buffer(-1.62).simplify(1.0); s = max(getattr(s, 'geoms', [s]), key=lambda p: p.area)
        if s.area > 14: out.append(Polygon([((x - pad) / (S - 2 * pad), (y - pad) / (S - 2 * pad)) for x, y in s.exterior.coords]))
    return out


def soften(g, B):
    """The raised pieces of this part take the light as the wall did: with its own normals, which are soft where two faces make one bent side."""
    q = g['q']; A, N = [], []
    for k in g['faces']: f = q.f[k]; A.append(np.linalg.inv(np.array([[*q.t[i][:2], 1] for i in f[2][:3]], float))); N.append(np.array([B[q.n[i][0]][:3, :3] @ np.array(q.n[i][2:5], float) for i in f[1][:3]]))
    def own(t): w = [np.array([*t, 1]) @ a for a in A]; k = max(range(len(w)), key=lambda k: w[k].min()); return unit(np.clip(w[k], 0, 1) @ N[k])
    g['soft'] = own


def prism(r, g, cell, h, less, dome=0., flat=.9, plain=False):
    """A raised piece over a part of the picture; its edge is worn off by `less`, but not where the wall ends; plain: as few triangles on top as it can have."""
    S = g['shape']; M, n = g['M'], g['n']; size = np.array([np.linalg.norm(M[0]), np.linalg.norm(M[1])]); cell = cell.intersection(S); done = 0; rim = unary_union([a.exterior for a in getattr(S, 'geoms', [S])])
    for c in getattr(cell, 'geoms', [cell]):
        if c.geom_type != 'Polygon' or c.area * size[0] * size[1] < 12: continue
        o = np.array(c.exterior.coords)[:-1]; o = o[[np.linalg.norm((a - b) * size) > .3 for a, b in zip(o, np.roll(o, 1, 0))]]
        if len(o) < 3: continue
        o = o if Polygon(o).exterior.is_ccw else o[::-1]; on = np.array([rim.distance(Point(*((a + b) / 2))) < 2e-3 for a, b in zip(o, np.roll(o, -1, 0))]); w = o * size; e = np.roll(w, -1, 0) - w; e /= np.linalg.norm(e, axis=1)[:, None]; way = np.c_[-e[:, 1], e[:, 0]]; i = []
        for k in range(len(o)):                              # every edge moves in by itself
            A = np.array([way[k - 1], way[k]]); d = np.array([0 if on[k - 1] else less, 0 if on[k] else less]); m = np.linalg.solve(A, d) if abs(np.linalg.det(A)) > .25 else way[k] * d.max(); i.append((w[k] + m * min(1, 2.2 * less / max(np.linalg.norm(m), 1e-6))) / size)
        i = np.array(i); own = g.get('soft', lambda t: n); at = lambda t, z: np.array([*t, 1]) @ M + own(t) * (z / max(own(t) @ n, .6)); mid = i.mean(0); wide = lambda t: unit((t - mid) @ M[:2]); q = r.q; cap = [r.point(g['bone'], at(t, h), own(t) + wide(t) * (.3 if dome else 0), t) for t in i]; top = r.point(g['bone'], at(mid, h + dome), n, mid)
        add = lambda *k: q.f.append((*zip(*(k if np.cross(P(k[1]) - P(k[0]), P(k[2]) - P(k[0])) @ n > 0 else k[::-1])), b'')); R, O = r.B[g['bone']][:3, :3], r.B[g['bone']][:3, 3]; P = lambda k: R @ q.v[k[0]][2:5] + O
        if plain and not dome and c.area > .995 * c.convex_hull.area:
            for k in range(1, len(o) - 1): add(cap[0], cap[k], cap[k + 1])
        elif dome or c.area > .995 * c.convex_hull.area:
            for k in range(len(o)): l = (k + 1) % len(o); add(cap[k], cap[l], top)
        else:                                                # a board with a piece cut out of it for the window
            know = {tuple(t): k for t, k in zip(o, cap)}
            for t in shapely.constrained_delaunay_triangles(Polygon(o)).geoms: add(*(know[tuple(x)] for x in t.exterior.coords[:3]))
        for k in range(len(o)):
            l = (k + 1) % len(o); out = unit(np.cross(at(o[l], 0) - at(o[k], 0), n)); out *= np.sign(out @ (((o[k] + o[l]) / 2 - mid) @ M[:2])) or 1
            r.face(np.array([at(i[k], h), at(i[l], h), at(o[l], 0), at(o[k], 0)]), [unit(out + flat * n)] * 4, [i[k], i[l], o[l] if not on[k] else i[l], o[k] if not on[k] else i[k]], g['bone'])
        done += 1
    return done


def rivet(r, g, u, v, low, size=3.1, high=2.0):
    M, n = g['M'], g['n']; c = np.array([u, v, 1]) @ M + n * low; x, y = unit(M[0]), unit(M[1]); A = np.arange(6) / 6 * 2 * np.pi; su, sv = np.linalg.norm(M[0]), np.linalg.norm(M[1]); rows = []
    for q, h in ((1, 0), (.74, .62)): rows.append([r.point(g['bone'], c + (x * np.cos(a) + y * np.sin(a)) * size * q + n * high * h, (x * np.cos(a) + y * np.sin(a)) * (1.2 - h) + n * (.3 + h), (u + np.cos(a) * size * q * 1.25 / su, v + np.sin(a) * size * q * 1.25 / sv)) for a in A])
    top = r.point(g['bone'], c + n * high, n, (u + size * .6 / su, v + size * .6 / sv)); right = np.cross(x, y) @ n > 0
    for k in range(6):
        l = (k + 1) % 6
        for t in ((rows[0][k], rows[0][l], rows[1][l]), (rows[0][k], rows[1][l], rows[1][k]), (rows[1][k], rows[1][l], top)): r.q.f.append((*zip(*(t if right else t[::-1])), b''))


def behind(g, uv):
    """The old plane: all in the dark of a joint."""
    q = g['q']
    for k in g['faces']:
        f = q.f[k]; t = []
        for _ in f[2]: q.t.append(uv); t.append(len(q.t) - 1)
        q.f[k] = (f[0], f[1], tuple(t), *f[3:])


def tiles(g): b = g['shape'].bounds; return [(i, j) for i in range(int(np.floor(b[0])) - 1, int(np.ceil(b[2])) + 1) for j in range(int(np.floor(b[1])) - 1, int(np.ceil(b[3])) + 1)]


def timber(r, g, rg):
    """Boards in an iron frame."""
    a = 1 / 490.; S = g['shape']
    for i, j in tiles(g):
        for l, h in zip([27] + SEAMS, SEAMS + [456]): prism(r, g, box(i + (l + 1) * a, j + 37 * a, i + (h - 1) * a, j + 376 * a), rg.uniform(.5, 1.7), 1.0)
        for k, (x0, y0, x1, y1) in enumerate(FRAME): prism(r, g, box(i + x0 * a, j + y0 * a, i + x1 * a, j + y1 * a), 3.2 if k != 2 else 2.0, 1.2)
        for x, y in RIVETS:
            if S.buffer(-4e-3).contains(Point(i + x * a, j + y * a)): rivet(r, g, i + x * a, j + y * a, 3.1)
    behind(g, (50.5 / 128, 18 / 128))


def rubble(r, g, shapes, rg, deep=4.2):
    count = 0
    for i, j in tiles(g):
        for k, s in enumerate(shapes): z = np.random.default_rng((i + 50) * 7919 + (j + 50) * 104729 + k).uniform(.6, 1.5); count += prism(r, g, translate(s, i, j), deep * z, 1.8, .6, .8)
    behind(g, (34.5 / 128, 113 / 128)); return count


def snow(r, g, rg, rim=15., cells=14):
    """A heap of snow in the shallow top of the roof, flush with its rim."""
    b = g['shape'].bounds; M = g['M']; x = np.linspace(0, 1, cells + 1); hill = [(rg.uniform(.15, .85, 2), rg.uniform(.18, .36), rg.uniform(3, 9)) for _ in range(9)]; Z = np.array([[rim * .9 + sum(h * np.exp(-((u - c[0]) ** 2 + (v - c[1]) ** 2) / s ** 2) for c, s, h in hill) * min(1, 5.5 * min(u, 1 - u, v, 1 - v)) ** .7 for u in x] for v in x])
    P = np.array([[np.array([b[0] + (b[2] - b[0]) * u, b[1] + (b[3] - b[1]) * v, 1]) @ M + g['n'] * Z[j, i] for i, u in enumerate(x)] for j, v in enumerate(x)]); N = np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0)); N *= np.sign((N @ g['n']).mean()); ids = [[r.point(g['bone'], P[j, i], N[j, i], (b[0] + (b[2] - b[0]) * u, b[1] + (b[3] - b[1]) * v)) for i, u in enumerate(x)] for j, v in enumerate(x)]; right = np.cross(P[0, 1] - P[0, 0], P[1, 1] - P[0, 0]) @ g['n'] > 0
    for j in range(cells):
        for i in range(cells):
            for t in ((ids[j][i], ids[j][i + 1], ids[j + 1][i + 1]), (ids[j][i], ids[j + 1][i + 1], ids[j + 1][i])): r.q.f.append((*zip(*(t if right else t[::-1])), b''))


def make(content, name, shapes):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; rg = np.random.default_rng(int(name[-2:])); size = lambda g: min(muri.wide(g)); tell = []
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    roof = lambda g: jumts.Roof(g['q'], B)
    for g in jumts.groups(m, B, 'wall_door01' if name == 'Object21' else 'wall_door03'):
        if size(g) > 100: timber(roof(g), g, rg); tell.append('timber')
        elif muri.wide(g)[0] > 100:
            for i, j in tiles(g):
                for x, y in RIVETS[:12]:
                    if g['shape'].buffer(-8e-3).contains(Point(i + x / 490, j + y / 490)): rivet(roof(g), g, i + x / 490, j + y / 490, 0)
    tell += [('stones', rubble(roof(g), g, shapes, rg)) for g in jumts.groups(m, B, 'house_stone') if size(g) > 40 and g['n'][2] > -.5 and not (g['n'][2] > .9 and muri.wide(g)[1] > 200)]
    sides = [g for g in jumts.groups(m, B, 'tile_wood04') if .3 < g['n'][2] < .95]
    if sides: tell += [('shingles', jumts.shingles(roof(g), g, 5.4, SHINGLES, {}, 352 * K)) for g in sides]; tell.append(('caps', jumts.caps(roof(sides[0]), sides, table=SHINGLES)))
    for g in jumts.groups(m, B, 'show_ston'):
        if g['shape'].area > .9 and name in ('Object82', 'Object83'): snow(roof(g), g, rg)
    for q in m.meshes if name in ('Object21', 'Object89') else ():                        # the heads with the rings stay on top of the boards
        if q.file.lower().startswith('wall_door02'): q.v = [(v[0], v[1], *(B[v[0]][:3, :3].T @ (np.array(v[2:5]) @ B[v[0]][:3, :3].T + [0, 2.9 * np.sign((B[v[0]][:3] @ [*v[2:5], 1])[1]), 0]))) for v in q.v]
    print(name, tell); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); shapes = cut_stones(mufiles.read(find(os.path.join(content, PLACE), 'house_stone_out.OZJ'))); print('stones in the picture', len(shapes))
    for name in sys.argv[3:] or ('Object77', 'Object78', 'Object79', 'Object80', 'Object82', 'Object83', 'Object21', 'Object89'):
        m = make(content, name, shapes); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
