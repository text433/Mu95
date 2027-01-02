"""gaismas.py <Content> <client src>: where the Christmas lights of Lorencia hang, worked out from the map's own houses,
walls and trees. Writes render/XmasLights.inc, which is kept in mulinux/christmas.patch."""
import os, struct, sys, tomllib
import numpy as np
from shapely.geometry import Polygon
from shapely.ops import unary_union
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [os.path.dirname(HERE)]
import bmd
CONTENT, SRC = sys.argv[1:3]
MAP = os.path.join(CONTENT, 'map/00-Lorencia/')
GROUND = 165
TREE = (13540, 13330)       # the bed of flowers on the square; also in render/Winter.h
WARM, MIXED, COLD = 0, 1, 2
ROOF = {115: .6, 117: .6, 118: .62, 120: .5}
rng = np.random.default_rng(7)
with open(os.path.join(CONTENT, 'map/maps.toml'), 'rb') as f:
    NAMES = {int(k): v for k, v in tomllib.load(f)['map']['0']['objects'].items()}


def objects():
    with open(MAP + 'terrain/EncTerrain1.obj', 'rb') as f: d = bmd.decrypt(f.read())
    return [struct.unpack_from('<h7f', d, 4 + 30 * i) for i in range(struct.unpack_from('<h', d, 2)[0])]


def turn(a):
    (cx, cy, cz), (sx, sy, sz) = np.cos(a), np.sin(a)
    return np.array([[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx], [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx], [-sy, cy * sx, cy * cx]])


def meshes(o):
    """The corners of a model of the map where it stands, and its triangles."""
    m = bmd.load(MAP + 'objects/%s.bmd' % NAMES[o[0]])
    W = []
    for b in m.bones:
        M = np.eye(4)
        if not b.dummy:
            M[:3, :3], M[:3, 3] = turn(np.array(b.act[0][1][0])), b.act[0][0][0]
            if b.parent >= 0: M = W[b.parent] @ M
        W.append(M)
    for q in m.meshes:
        V = np.array([(W[v[0]] @ [*v[2:5], 1])[:3] for v in q.v])
        yield V * o[7] @ turn(np.radians(o[4:7])).T + np.array(o[1:4]), np.array([f[0] for f in q.f])


def points(o): return np.concatenate([V for V, _ in meshes(o)])
def triangles(o): return np.concatenate([V[F] for V, F in meshes(o)])


BULBS = []      # x, y, z, colours, a wire to the one before


def string(a, b, sag, colours, step=46):
    a, b = np.asarray(a, float), np.asarray(b, float)
    n = max(2, round(np.linalg.norm(b - a) / step))
    for i in range(n + 1):
        t = i / n
        p = a + (b - a) * t
        BULBS.append((p[0], p[1], p[2] - sag * 4 * t * (1 - t), colours, i > 0))


def hung(line, colours, every, sag, step=42):
    """Lamps along a line that lies on a surface, closed or open: hooks at equal places, between them the
    wire hangs only as much as it can without leaving the surface."""
    seg = np.linalg.norm(np.diff(line, axis=0), axis=1)
    at = np.concatenate([[0], np.cumsum(seg)])
    hooks = max(1, round(at[-1] / every))
    per = max(2, round(at[-1] / hooks / step))
    for i in range(hooks * per + 1):
        s = at[-1] * i / (hooks * per)
        t = i % per / per
        p = [np.interp(s, at, line[:, c]) for c in range(3)]
        BULBS.append((p[0], p[1], p[2] - sag * 4 * t * (1 - t), colours, i > 0))


def eaves(T, colours, every=170, sag=5, out=2.5):
    """Along the edge of a roof, T = its triangles: right under it, all around."""
    roof = unary_union([Polygon(t[:, :2]).buffer(.6) for t in T if Polygon(t[:, :2]).area > 1]).buffer(6).buffer(-6)
    roof = roof.buffer(-22, join_style='mitre').buffer(22, join_style='mitre')      # no ends of beams
    for part in getattr(roof, 'geoms', [roof]):
        if part.area < 20000: continue
        edge = part.simplify(4).exterior
        line = []
        for s in np.linspace(0, edge.length, int(edge.length / 12) + 1):
            p, q = (np.array(edge.interpolate((s + d) % edge.length).coords[0]) for d in (0, 1))
            n = np.array([(q - p)[1], -(q - p)[0]]) * (1 if edge.is_ccw else -1)
            n /= np.linalg.norm(n) + 1e-9
            # the lowest point of the roof at this place of its edge
            z = [height(T, p - n * d) for d in (1.5, 4, 8)]
            z = [v for v in z if v is not None]
            if z: line.append([*(p + n * out), min(z) + 1])
        hung(np.array(line), colours, every, sag)


def height(T, p):
    """The lowest place of these triangles over p."""
    a, b, c = T[:, 0], T[:, 1], T[:, 2]
    d = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (c[:, 0] - a[:, 0]) * (b[:, 1] - a[:, 1])
    d = np.where(np.abs(d) < 1e-3, np.nan, d)
    u = ((p[0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (p[1] - a[:, 1]) * (c[:, 0] - a[:, 0])) / d
    v = ((p[1] - a[:, 1]) * (b[:, 0] - a[:, 0]) - (p[0] - a[:, 0]) * (b[:, 1] - a[:, 1])) / d
    k = (u >= -1e-3) & (v >= -1e-3) & (u + v <= 1.001)
    z = a[:, 2] + u * (b[:, 2] - a[:, 2]) + v * (c[:, 2] - a[:, 2])
    return z[k].min() if k.any() else None


def reach(T, p, way):
    """How far it is from p along way to the first of these triangles."""
    a, e, f = T[:, 0], T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]
    h = np.cross(way, f)
    d = (e * h).sum(1)
    d = np.where(np.abs(d) < 1e-6, np.nan, d)
    s = p - a
    u = (s * h).sum(1) / d
    q = np.cross(s, e)
    v, t = (q * way).sum(1) / d, (f * q).sum(1) / d
    t = t[(u >= 0) & (v >= 0) & (u + v <= 1) & (t > 0)]
    return t.min() if len(t) else None


def face(a, b, z, way, colours, every=150, sag=15, step=42):
    """Along a wall from a to b, seen from the side that way points to: every lamp on the face itself."""
    a, b, way = np.array(a, float), np.array(b, float), np.array(way, float)
    hooks = max(1, round(np.linalg.norm(b - a) / every))
    per = max(2, round(np.linalg.norm(b - a) / hooks / step))
    wired = False
    for i in range(hooks * per + 1):
        t = i % per / per
        p = np.array([*(a + (b - a) * i / (hooks * per)), z - sag * 4 * t * (1 - t)])
        d = reach(WALL, p, way)
        if d is None or d > 190: wired = False; continue
        BULBS.append((*(p + way * (d - 2.5)), colours, wired))
        wired = True


town = [o for o in objects() if 11000 < o[1] < 15800 and 10400 < o[2] < 15200]
# the inn: all its parts have one roof
INN = np.concatenate([triangles(o) for o in town if o[0] in (125, 126)])
eaves(INN, MIXED)
# the other houses and tents; the share of its height above which a house is roof
for o in town:
    if o[0] in ROOF:
        T = triangles(o)
        z = T[:, :, 2]
        eaves(T[z.min(1) > z.min() + ROOF[o[0]] * np.ptp(z)], MIXED if o[0] != 115 else WARM)
# The town wall, on the side that the camera sees: it looks north-east, so the inner face of the walls in the north and
# east, the outer one of those in the south and west. The gates stay free.
WALL = np.concatenate([triangles(o) for o in town if 76 <= o[0] <= 78])
W0, W1, S0, S1 = 11300, 15500, 10700, 14900
IN, OUT = GROUND + 158, GROUND + 205
for a, b in (((W0, S1 - 120), (13095, S1 - 120)), ((13705, S1 - 120), (W1, S1 - 120))): face(a, b, IN, (0, 1, 0), WARM)
for a, b in (((W1 - 120, S0), (W1 - 120, 12495)), ((W1 - 120, 13105), (W1 - 120, S1))): face(a, b, IN, (1, 0, 0), WARM)
for a, b in (((W0, S0 - 220), (13095, S0 - 220)), ((13705, S0 - 220), (W1, S0 - 220))): face(a, b, OUT, (0, 1, 0), WARM)
for a, b in (((W0 - 220, S0), (W0 - 220, 12495)), ((W0 - 220, 13105), (W0 - 220, S1))): face(a, b, OUT, (1, 0, 0), WARM)
# the big tree: a spiral, and strings from its top to the inn and the fountain
for i in range(150):
    t = (i / 149) ** .86
    r = (165 * (1 - t) ** .9 + 20) * .97
    a = i * 2 * np.pi / 15.5 - 8 * t
    BULBS.append((TREE[0] + np.cos(a) * r, TREE[1] + np.sin(a) * r, GROUND + 92 + 492 * t, MIXED, False))
top = np.array([*TREE, GROUND + 590.])
ends = [np.array([12979, y, 434.]) for y in (13780, 13130, 12480)]
# ... and to the top of whatever stands near these two places
for x, y in ((14100, 12800), (13760, 14270)):
    P = np.concatenate([points(o) for o in town if np.hypot(o[1] - x, o[2] - y) < 300 and not o[0] <= 27])
    P = P[np.hypot(P[:, 0] - x, P[:, 1] - y) < 260]
    ends.append(P[(P[:, 2] - .4 * np.hypot(P[:, 0] - x, P[:, 1] - y)).argmax()])
for to in ends: string(top, to, 95, MIXED, 52)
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
