"""gaismas.py <Content> <client src>: where the Christmas lights of Lorencia hang, worked out from the map's own houses,
walls and trees. Writes render/XmasLights.inc, which is kept in mulinux/christmas.patch."""
import os, struct, sys, tomllib
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [os.path.dirname(HERE)]
import bmd
CONTENT, SRC = sys.argv[1:3]
MAP = os.path.join(CONTENT, 'map/00-Lorencia/')
GROUND = 165
TREE = (13540, 13330)       # the bed of flowers on the square; also in render/Winter.h
WARM, MIXED, COLD = 0, 1, 2
rng = np.random.default_rng(7)
with open(os.path.join(CONTENT, 'map/maps.toml'), 'rb') as f:
    NAMES = {int(k): v for k, v in tomllib.load(f)['map']['0']['objects'].items()}


def objects():
    with open(MAP + 'terrain/EncTerrain1.obj', 'rb') as f: d = bmd.decrypt(f.read())
    return [struct.unpack_from('<h7f', d, 4 + 30 * i) for i in range(struct.unpack_from('<h', d, 2)[0])]


def turn(a):
    (cx, cy, cz), (sx, sy, sz) = np.cos(a), np.sin(a)
    return np.array([[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx], [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx], [-sy, cy * sx, cy * cx]])


def points(o):
    m = bmd.load(MAP + 'objects/%s.bmd' % NAMES[o[0]])
    W = []
    for b in m.bones:
        M = np.eye(4)
        if not b.dummy:
            M[:3, :3], M[:3, 3] = turn(np.array(b.act[0][1][0])), b.act[0][0][0]
            if b.parent >= 0: M = W[b.parent] @ M
        W.append(M)
    V = np.array([(W[v[0]] @ [*v[2:5], 1])[:3] for q in m.meshes for v in q.v])
    return V * o[7] @ turn(np.radians(o[4:7])).T + np.array(o[1:4])


def hull(P):
    P = P[np.lexsort((P[:, 1], P[:, 0]))]
    def half(Q):
        h = []
        for p in Q:
            while len(h) > 1 and np.linalg.det([h[-1][:2] - h[-2][:2], p[:2] - h[-1][:2]]) <= 0: h.pop()
            h.append(p)
        return h[:-1]
    return half(P) + half(P[::-1])


BULBS = []      # x, y, z, colours, a wire to the one before


def string(a, b, sag, colours, step=46):
    a, b = np.asarray(a, float), np.asarray(b, float)
    n = max(2, round(np.linalg.norm(b - a) / step))
    for i in range(n + 1):
        t = i / n
        p = a + (b - a) * t
        BULBS.append((p[0], p[1], p[2] - sag * 4 * t * (1 - t), colours, i > 0))


def swags(corners, colours, every=200, sag=26):
    """Along a line of corners, hung up at equal places."""
    for a, b in zip(corners, corners[1:]):
        a, b = np.asarray(a, float), np.asarray(b, float)
        n = max(1, round(np.linalg.norm(b - a) / every))
        for i in range(n): string(a + (b - a) * i / n, a + (b - a) * (i + 1) / n, sag, colours)


town = [o for o in objects() if 11200 < o[1] < 15560 and 10600 < o[2] < 15000]
# the inn: all its parts under one roof edge
inn = np.concatenate([points(o) for o in town if 121 <= o[0] <= 126 and 11900 < o[1] < 13000 and 11900 < o[2] < 13850])
(x0, y0, _), (x1, y1, _) = inn.min(0), inn.max(0)
EAVES = GROUND + 268
swags([(x0, y0, EAVES), (x1, y0, EAVES), (x1, y1, EAVES), (x0, y1, EAVES), (x0, y0, EAVES)], MIXED)
# the other houses and tents: the outermost points of a roof are its eaves
for o in town:
    if o[0] in (115, 117, 118, 120):
        P = points(o)
        P = P[P[:, 2] > GROUND + .45 * np.ptp(P[:, 2])]
        edge = hull(P)
        edge = [p + [0, 0, 4] for p in edge]
        keep = [edge[0]]
        for p in edge[1:]:
            if np.linalg.norm(p - keep[-1]) > 60: keep.append(p)
        swags(keep + [keep[0]], MIXED if o[0] != 115 else WARM, 220, 16)
# the town wall, on its inner side; the gates stay free
TOP = GROUND + 268
W0, W1, S0, S1 = 11330, 15440, 10720, 14860
for a, b in (((W0, S0), (13050, S0)), ((13720, S0), (W1, S0)), ((W0, S1), (13050, S1)), ((13720, S1), (W1, S1)),
             ((W0, S0), (W0, 12480)), ((W0, 13100), (W0, S1)), ((W1, S0), (W1, 12480)), ((W1, 13100), (W1, S1))):
    swags([(*a, TOP), (*b, TOP)], WARM, 300, 55)
# the big tree: a spiral, and strings from its top to the inn and the fountain
for i in range(150):
    t = (i / 149) ** .86
    r = (165 * (1 - t) ** .9 + 20) * .97
    a = i * 2 * np.pi / 15.5 - 8 * t
    BULBS.append((TREE[0] + np.cos(a) * r, TREE[1] + np.sin(a) * r, GROUND + 92 + 492 * t, MIXED, False))
top = (*TREE, GROUND + 590)
for to in ((x1, 13780, EAVES), (x1, 13130, EAVES), (x1, 12480, EAVES), (14100, 12800, GROUND + 318), (13760, 14270, GROUND + 190)):
    string(top, to, 95, MIXED, 52)
# the trees of the town, and the edge of the fountain
for o in town:
    if o[0] <= 12 or o[0] == 105:
        P = points(o)
        P = P[(P[:, 2] > GROUND + 150) | (o[0] == 105)]
        if o[0] == 105:
            string_r = 196
            for a in np.linspace(0, 2 * np.pi, 25): BULBS.append((o[1] + np.cos(a) * string_r, o[2] + np.sin(a) * string_r, GROUND + 78, COLD, a > 0))
            continue
        P = P[rng.permutation(len(P))]
        chosen = [P[0]]
        while len(chosen) < 34:
            d = np.min([np.linalg.norm(P - c, axis=1) for c in chosen], 0)
            chosen.append(P[d.argmax()])
        BULBS += [(*p, WARM, False) for p in chosen]
out = ['// The Christmas lights of Lorencia: x, y, z, colours (0 warm, 1 mixed, 2 cold), a wire to the one before.',
       '// Made by modeli-3d/riki/ziema/gaismas.py, do not edit.']
row = ['{%d,%d,%d,%d,%d},' % (*np.round(b[:3]), b[3], b[4]) for b in BULBS]
out += [''.join(row[i:i + 8]) for i in range(0, len(row), 8)]
with open(os.path.join(SRC, 'render/XmasLights.inc'), 'w', newline='\n') as f: f.write('\n'.join(out) + '\n')
print(len(BULBS), 'lights')
