"""zimes.py <Content> <out Content>: the wooden signs of Lorencia, hanging (Sign01) and standing (Sign02), and those of Devias (Object36, Object28).

The board was a box with planks, a plate and nails painted on it.  Now the planks, the plate and the nails are there, with the same picture on the
same places.  The ironwork above the hanging board is forged: round bars with collars, scrolls, drops and a red stone, where the flat picture had
them.  The board still swings on its own bone, with its two rings.  The posts of the standing one are hewn, with a cut top.
In Devias snow lies on the boards, the bar, the posts and round their feet, where the picture had it.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import MAP, find
from celms import Skin
unit = detail.unit
rg = np.random.default_rng(96)
ROWS = (0, .165, .335, .525, .68)                            # the planks in the picture (notice.OZJ)
PLATE = (.09, .06, .912, .583)
NAILS = ((.134, .102), (.867, .102), (.134, .523), (.867, .523))
DEVIAS = os.path.join('map', '02-Devias', 'objects'); SNOW = (.86, .98, .76, .97)
LOOKS = {MAP: (ROWS, PLATE, NAILS), DEVIAS: ((0, .19, .365, .55, .68), (.085, .065, .915, .612), ((.134, .55), (.867, .55)))}


def on(s, B, bone): s.bone, s.R, s.o = bone, B[bone][:3, :3], B[bone][:3, 3]


def quad(s, P, n, T):
    s.face(*(k := [s.point(p, m, t) for p, m, t in zip(P, n if np.ndim(n) == 2 else [n] * 4, T)])[:3]); s.face(k[0], k[2], k[3])


def slab(s, box, y, out, deep, uv, edge=.7, rough=0., n=6):
    """One half of a plank: from the middle y towards `out`, `deep` thick, with worn edges; uv(x, z)."""
    x0, x1, z0, z1 = box; X = np.linspace(x0, x1, n + 1); up, lo = np.full(n + 1, z1) - np.abs(rg.normal(0, rough, n + 1)), np.full(n + 1, z0) + np.abs(rg.normal(0, rough, n + 1)); ya, yb, yc = y, y + out * (deep - edge), y + out * deep; o = np.array([0, out, 0.]); e = edge * .8
    cx = np.clip(X, x0 + e, x1 - e); put = lambda P, N: quad(s, P, N, [uv(min(max(p[0], x0 + e), x1 - e), min(max(p[2], z0 + e), z1 - e)) for p in P])
    for i in range(n):
        a, b = i, i + 1; put([(cx[a], yc, lo[a] + e), (cx[b], yc, lo[b] + e), (cx[b], yc, up[b] - e), (cx[a], yc, up[a] - e)], o)
        for z, way in ((up, 1), (lo, -1)):
            w = np.array([0, 0., way]); put([(X[a], yb, z[a]), (X[b], yb, z[b]), (cx[b], yc, z[b] - way * e), (cx[a], yc, z[a] - way * e)], unit(w + 1.2 * o)); put([(X[a], ya, z[a]), (X[b], ya, z[b]), (X[b], yb, z[b]), (X[a], yb, z[a])], w)
    for i, way in ((0, -1), (n, 1)):
        w = np.array([way, 0., 0]); put([(X[i], yb, lo[i]), (X[i], yb, up[i]), (cx[i], yc, up[i] - e), (cx[i], yc, lo[i] + e)], unit(w + 1.2 * o)); put([(X[i], ya, lo[i]), (X[i], ya, up[i]), (X[i], yb, up[i]), (X[i], yb, lo[i])], w)


def board(s, x0, x1, z0, z1, y0, y1, look=LOOKS[MAP]):
    """Planks, plate and nails, on both sides; u runs the other way on the back."""
    ROWS, PLATE, NAILS = look
    mid = (y0 + y1) / 2; half = (y1 - y0) / 2; Z = lambda v: z1 - v / .68 * (z1 - z0)
    for out in (-1, 1):
        left = (lambda u: x0 + u * (x1 - x0)) if out < 0 else (lambda u: x1 - u * (x1 - x0)); uv = lambda x, z, out=out: ((x - x0) / (x1 - x0) if out < 0 else (x1 - x) / (x1 - x0), (z1 - z) / (z1 - z0) * .68)
        for a, b in zip(ROWS, ROWS[1:]): k = rg.uniform(-.25, .25); slab(s, (x0 + k, x1 + k, Z(b) + .2, Z(a) - .2), mid, out, half - rg.uniform(0, .35), uv, .8, .22)
        a, b = sorted((left(PLATE[0]), left(PLATE[2]))); slab(s, (a, b, Z(PLATE[3]), Z(PLATE[1])), mid, out, half + 1.0, uv, .5, .08, 4); face = mid + out * (half + 1.0)
        for u, v in NAILS:
            c = np.array([left(u), face, Z(v)]); R = 1.25 * (x1 - x0) / 80; rings = []
            for t in (0, .6, 1.2):
                w = np.linspace(0, 2 * np.pi, 8); rings.append(np.array([c + [np.cos(q) * R * np.cos(t), out * R * .8 * np.sin(t), np.sin(q) * R * np.cos(t)] for q in w]))
            s.grid(rings, [[(u + .016 * np.cos(t) * np.cos(q), v - .016 * np.cos(t) * np.sin(q)) for q in np.linspace(0, 2 * np.pi, 8)] for t in (0, .6, 1.2)], lambda i, j, p: p - c + [0, out * .6, 0]); top = [s.point(p, (0, out, 0), (u, v)) for p in rings[-1][:-1]]
            for k in range(1, len(top) - 1): s.face(top[0], top[k], top[k + 1])


def bar(s, line, radius, sides=6, flat=1.):
    """Forged iron along a line: light above, dark below, as the strip of the picture is."""
    line = np.asarray(line, float); n = len(line); radius = np.broadcast_to(radius, n); along = np.gradient(line, axis=0); rows, tex = [], []; a = np.linspace(0, 2 * np.pi, sides + 1); seg = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]
    side = np.array([0, 1., 0]) if abs(unit(along[0])[1]) < .9 else np.array([1., 0, 0])
    for i in range(n):
        d = unit(along[i]); side = unit(side - d * (side @ d)); other = np.cross(d, side); N = np.cos(a)[:, None] * side * flat + np.sin(a)[:, None] * other; rows.append(line[i] + N * radius[i]); tex.append([s.look(q) if hasattr(s, 'look') else (.036 * (.5 - .5 * q[2]) ** .8 + .002, .71 + .26 * abs((seg[i] / 60) % 2 - 1)) for q in N])
    s.grid(rows, tex, lambda i, j, p: p - line[i] if radius[i] > 1e-3 else along[i] * (1 if i else -1))


def smooth(pts, n):
    from karogs import through
    pts = np.array(pts, float); return np.array([through(pts, t) for t in np.linspace(0, len(pts) - 1.0001, n)])


def collar(s, c, d, r, w=.9): d = unit(np.array(d, float)); c = np.array(c, float); bar(s, [c - d * w, c - d * w * .6, c + d * w * .6, c + d * w], [r * .8, r, r, r * .8], 8)


def iron(s):
    """The bracket: bar, brace, and the scrolls over and under it."""
    y, z = 1.7, 62.9; E = lambda h, v, side: np.array([-64.9 + side * h * 107.9, 1.5, 81.8 - v * 26.6]); bar(s, [(x, y, z) for x in np.linspace(-112, 1, 8)], 2.9, 8)
    bar(s, [(-112 - q, y, z) for q in (-.5, .6, 1.5, 2.6, 3.8, 5, 6, 6.6)], [3.4, 3.5, 2.2, 2.9, 3.3, 2.7, 1.5, .01], 8); bar(s, smooth([(-43, y, 60.5), (-28, y, 48.0), (-12, y, 37.0), (.9, y, 29.6)], 8), 2.4, 8)
    for x in (-98, -72.2, -46, -6): collar(s, (x, y, z), (1, 0, 0), 3.7)
    collar(s, (-36, y, 54.6), (-15, 0, 12.3), 3.1); collar(s, (-5, y, 32.7), (-13, 0, 8), 3.1)
    for side in (1, -1):
        e = lambda *p: [E(h, v, side) for h, v in p]; arch = smooth(e((0, .17), (.09, .175), (.18, .27), (.245, .42), (.30, .59)), 14); bar(s, arch, np.linspace(1.25, .95, 14))
        tip = E(.385, .50, side); w = np.linspace(0, 1, 16); curl = np.array([tip + [side * np.cos(np.pi * 1.1 - q * 8.2) * (6.6 - 5.3 * q), 0, np.sin(np.pi * 1.1 - q * 8.2) * (4.2 - 3.3 * q)] for q in w]); bar(s, curl, np.linspace(1.05, .6, 16), 5)      # the volute at the end
        for c, rx, rz, r in (((.082, .33), 6.2, 2.5, .6), ((.205, .47), 3.4, 2.7, .6)): o = E(*c, side); bar(s, [o + [np.cos(q) * rx, 0, np.sin(q) * rz] for q in np.linspace(0, 2 * np.pi, 13)], r, 5)
        for h, v0, v1 in ((.335, .46, .30), (.435, .58, .40)): a, b = E(h, v0, side), E(h, v1, side); bar(s, [a - [0, 0, 2], a, a * .5 + b * .5, a * .25 + b * .75, b], [.6, .6, .55, 1.1, .01], 5)      # spears
    a, b = E(0, .19, 1), E(0, -.03, 1); bar(s, [a + (b - a) * q for q in (0, .15, .3, .45, .6, .75, 1)], [1.5, 1.7, .9, .9, 1.9, 1.2, .01], 6)
    for h in np.linspace(-.42, .42, 13):                     # drops under the bar
        big = 1.25 if abs(h) < .02 else 1 if round(h / .07) % 2 == 0 else .7; c = E(h, 0, 1); bar(s, [(c[0], y, 60.6 - q * big) for q in (0, .9, 1.7, 2.7, 3.8, 5.0)], [.5 * big, .45 * big, 1.1 * big, 1.25 * big, .7 * big, .01], 5)


def stone(s):
    """The dark red stone of the picture, as a dome on both sides with its rim."""
    for out in (-1, 1):
        rows, tex = [], []
        for t in np.linspace(0, 1.5, 5): a = np.linspace(0, 2 * np.pi, 17); rows.append(np.array([(-64.9 + np.cos(q) * 14.6 * np.cos(t), 1.5 + out * 2.3 * np.sin(t), 67.2 + np.sin(q) * 6.2 * np.cos(t)) for q in a])); tex.append([(.5 + .12 * np.cos(q) * np.cos(t), .55 - .19 * np.sin(q) * np.cos(t)) for q in a])
        s.grid(rows, tex, lambda i, j, p: p - np.array([-64.9, 1.5, 67.2]) + [0, out * .5, 0])


def post(s, cx, cy, r, z0, z1, uv):
    A = np.linspace(0, 2 * np.pi, 17); rows, tex = [], []; base = np.array([(np.sign(np.cos(a)) * abs(np.cos(a)) ** .42, np.sign(np.sin(a)) * abs(np.sin(a)) ** .42) for a in A]); bend = rg.normal(0, .25, (2, 2)); Z = np.r_[np.linspace(z0, z1 - 5, 9), z1 - 1.2, z1]
    for i, z in enumerate(Z):
        f = (z - z0) / (z1 - z0); k = r * (1.07 - .09 * f) * (1 if z <= z1 - 5 else .86 if i == 9 else .62); ring = base * k * (1 + .03 * np.sin(3 * A[:, None] + 5 * f + cx)); c = np.array([cx, cy]) + bend[0] * np.sin(np.pi * f) * 1.4 + bend[1] * np.sin(2 * np.pi * f); rows.append(np.c_[c + ring, np.full(17, z)]); tex.append([uv(abs(1 - ((q / (2 * np.pi)) * 4) % 2), f) for q in A])
    s.grid(rows, tex, lambda i, j, p: [*(p[:2] - [cx, cy]), 0]); top = [s.point(p, (0, 0, 1), uv(.2 + .6 * abs(np.cos(q)), .98 - .03 * np.sin(q))) for p, q in zip(rows[-1][:-1], A)]
    for k in range(1, len(top) - 1): s.face(top[0], top[k], top[k + 1])


def ridge(s, x0, x1, y, half, z, high, n=14):
    """Snow along the top of something, from x0 to x1."""
    X = np.linspace(x0, x1, n + 1); H = high * np.sin(np.pi * np.linspace(.05, .95, n + 1)) ** .4 * rg.uniform(.75, 1.2, n + 1); A = np.linspace(-.3, np.pi + .3, 9); u0, u1, v0, v1 = SNOW
    s.grid([[np.array([x, y + np.cos(a) * half * (1 if 0 < i < n else .5), z + max(np.sin(a), -.25) * h]) for a in A] for i, (x, h) in enumerate(zip(X, H))], [[(u0 + (u1 - u0) * k / 8, v0 + (v1 - v0) * abs((i / 7) % 2 - 1)) for k in range(9)] for i in range(n + 1)], lambda i, j, p: p - np.array([p[0], y, z - high]))


def heap(s, x, y, rows):
    """A round lump of snow: rows = (height, radius)."""
    T = np.linspace(0, 2 * np.pi, 13); wob = 1 + .12 * np.sin(T * 2 + x) + .06 * np.sin(T * 3); wob[-1] = wob[0]; u0, u1, v0, v1 = SNOW; n = len(rows) - 1
    s.grid([[np.array([x + np.cos(t) * r * e, y + np.sin(t) * r * e, z]) for t, e in zip(T, wob)] for z, r in rows], [[((u0 + u1) / 2 + (u1 - u0) / 2 * np.cos(t) * (1 - i / n), (v0 + v1) / 2 + (v1 - v0) / 2 * np.sin(t) * (1 - i / n)) for t in T] for i in range(n + 1)], lambda i, j, p: p - np.array([x, y, rows[0][0] - 2]))


def devias(src, name):
    m = bmd.load(find(src, name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; s = Skin(m.meshes[0], B[0]); look = LOOKS[DEVIAS]
    if name == 'Object28':
        board(s, -48.6, 50.8, 62.8, 124.7, -5.9, .9, look); ridge(s, -47.6, 49.8, -2.5, 4.6, 124.2, 6.2)
        for x in (-31.15, 32.75): post(s, x, 3.6, 5.9, -.5, 134.4, lambda a, f: (.93 - .80 * f, .76 + .19 * a)); heap(s, x, 3.6, [(133, 6.6), (135.5, 6.4), (138, 4.6), (139.3, 2.2), (139.6, .1)]); heap(s, x, 3.6, [(-1, 17), (2, 15.5), (4.6, 11.5), (6.6, 7.5), (7.2, 5)])
        return m
    K = 141.2 / 107.9; forge = Skin(m.meshes[2], B[0]); ring = lambda q: (lambda t: (.5 - .425 * np.sin(t), .5 - .425 * np.cos(t)))(1.75 * (.5 - .5 * q[2]) ** .7); forge.look = ring; gem = Skin(m.meshes[1], B[0]); iron(forge); stone(gem)          # the ring in the picture is white with snow on top and black at the side
    gem.q.t = [(u, .5 + (v - .55) * .75) for u, v in gem.q.t]
    for q in (forge.q, gem.q):                               # the sign of Lorencia, larger
        for i, v in enumerate(q.v): p = B[0][:3, :3] @ np.array(v[2:5]) + B[0][:3, 3]; p = np.array([-85.6, 1.65, 58.8]) + (p - [-64.9, 1.7, 55.2]) * K; q.v[i] = (*v[:2], *(B[0][:3, :3].T @ (p - B[0][:3, 3])))
    for x in (-118.9, -71.4): bar(forge, [(x, 1.65 + np.cos(a) * 7.2, 60.4 + np.sin(a) * 7.2) for a in np.linspace(0, 2 * np.pi, 15)], .95, 6)
    ridge(s, -146, -2, 1.65, 3.6, 71.2, 3.4, 18); on(s, B, 1); board(s, -144.3, -44.9, -11.7, 50.3, -1.5, 5.3, look); ridge(s, -143.3, -45.9, 1.9, 4.6, 49.8, 6.0); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; src = os.path.join(content, MAP); folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in ('Sign01', 'Sign02'):
        m = bmd.load(find(src, name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; s = Skin(m.meshes[0], B[0])
        if name == 'Sign01':
            iron(s); stone(Skin(m.meshes[1], B[0])); on(s, B, 1); board(s, -102.9, -43.7, .1, 52.9, -2.3, 5.1); m.meshes = m.meshes[:2]
            for x in (-90.4, -54.1): bar(s, [(x, 1.65 + np.cos(a) * 5.5, 56.05 + np.sin(a) * 5.5) for a in np.linspace(0, 2 * np.pi, 15)], .75, 6)
        else:
            board(s, -48.6, 50.8, 62.8, 124.7, -5.9, .9)
            for x in (-31.15, 32.75): post(s, x, 3.6, 5.9, -.5, 134.4, lambda a, f: (.99 - .83 * f, .69 + .25 * a))
        bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
    folder = os.path.join(out, DEVIAS); os.makedirs(folder, exist_ok=True)
    for name in ('Object28', 'Object36'): m = devias(os.path.join(content, DEVIAS), name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
