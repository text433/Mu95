"""kauli.py <Content> <out Content> [map/model ...]: the skulls, the bones and the skeletons of the Dungeon, Lost Tower and Atlans (MODELS).

All of them are put together from the same few old pieces.  A skull was a smooth egg with a face painted on it and a bone was a square stick.  Now the
eyes, the nose and the temples are hollow, the brow, the cheekbones and the jaw stand out, and they stand where the old picture shows them.  Every bone
has its round head and its two knuckles, and the hands have five fingers with joints.  The chest was a box with ribs painted on it; now it is twelve
ribs, the breastbone and the spine.  Places, sizes, turns, movements and the picture stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from celms import Skin
from ozols import find
from zimes import smooth
unit = detail.unit
MODELS = {'01-Dungeon': (19, 32, 33, 44, 45, 46, 47, 48, 54), '04-LostTower': (17, 18, 35, 36, 37, 38, 39), '07-Atlans': (36, 37, 38)}


# ---- the skull: h up, f to the front, z to the side; the middle of the old skull is 0
def egg(p, c, r): q = (p - c) / r; k = np.linalg.norm(q, axis=-1); return k * (k - 1) / (np.linalg.norm(q / r, axis=-1) + 1e-9)


def rod(p, a, b, r): a, b = np.array(a, float), np.array(b, float); t = np.clip((p - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1); return np.linalg.norm(p - a - t[..., None] * (b - a), axis=-1) - r


def join(a, b, k): t = np.clip(.5 + .5 * (b - a) / k, 0, 1); return b + (a - b) * t - k * t * (1 - t)


def skull(p):
    """How far outside the bone the points p are."""
    p = p * (1, 1, 0) + np.abs(p) * (0, 0, 1); d = egg(p, (3.3, -3.2, 0), (7.8, 11.2, 9.4)); d = join(d, egg(p, (4.2, 1.2, 0), (6.2, 6.6, 7.4)), 2.)
    d = join(d, egg(p, (-4.2, 2.2, 0), (5.2, 5.6, 5.2)), 1.6); d = join(d, egg(p, (-10., 1.6, 0), (4.0, 5.3, 4.9)), 1.2); d = join(d, rod(p, (-12.3, 5.2, 0), (-12., 4.6, 2.2), 1.5), 1.2)
    d = join(d, rod(p, (-4., -.8, 5.3), (-10.5, .6, 4.1), .9), 1.)                                         # the back of the jaw
    d = join(d, rod(p, (-1.9, 6., 5.4), (-1.4, -1.5, 8.7), 1.05), .9); d = join(d, rod(p, (3.9, 7.5, 1.2), (3.2, 5.8, 7.0), 1.15), 1.2); d = join(d, rod(p, (3., 7.2, 0), (-1.2, 8.4, 0), .95), .9)
    for c, r in (((.9, 8.0, 4.2), (2.5, 4.4, 2.65)), ((-4.1, 8.4, 0), (2.1, 2.6, 1.5)), ((-1.0, 1.6, 10.6), (3.6, 3.6, 2.6)), ((-6.0, 4.0, 7.6), (2.6, 3.4, 2.6))): d = -join(-d, egg(p, c, r), .5)
    return d + .45 * np.exp(-((p[..., 0] + 9.0) / .45) ** 2) * (p[..., 1] > 3)                               # the line of the mouth


HIGH = np.array([10.9, 9.8, 7.8, 5.6, 4.1, 3.1, 1.9, .2, -1.1, -2.3, -3.7, -5.3, -6.9, -8.3, -9.0, -9.7, -11.6, -13.1])
TURN = np.radians([0, 11, 20, 31, 42, 50, 58, 68, 82, 108, 140, 180]); TURN = np.r_[TURN, 2 * np.pi - TURN[-2:0:-1], 2 * np.pi]


def head():
    """Points (row, column, 3) of the skull and their places in the picture."""
    mid = np.interp(HIGH, (-7, -4, -1.5), (1.6, .4, -2.4)); way = np.c_[0 * TURN, np.cos(TURN), np.sin(TURN)]; t = np.arange(0, 16, .05); rows, tex = [], []
    for h, c in zip(HIGH, mid):
        o = np.array([h, c, 0]); d = skull(o + way[:, None] * t[:, None]); k = (d > 0).argmax(1); rows.append(o + way * np.maximum(t[k], .3)[:, None])
    rows = [np.repeat([[11.15, mid[0] + .6, 0]], len(TURN), 0)] + rows + [np.repeat([[-13.7, 2.2, 0]], len(TURN), 0)]; P = np.array(rows); z = np.abs(P[..., 2]); side = np.clip((np.abs(np.arctan2(way[:, 2], way[:, 1])) - .82) / .36, 0, 1)[None] * np.interp(P[..., 0], (-8, -5), (.25, 1)); u = np.sign(P[..., 2]) * (np.minimum(z, 5.7) + side * 3.8)    # the eyes are painted on the front only
    T = np.stack([.589 + .0138 * u, .318 + .01216 * (8.9 - P[..., 0])], -1); back = (P[..., 1] < -3.4) & (P[..., 0] > -6); T[back] = np.c_[.589 + .010 * u[back], .300 + .0035 * (11 - P[..., 0][back])]; return P, T


def one_skull(s, p, shape, tex):
    up = unit(p[[5, 6]].mean(0) - p[[34, 36]].mean(0)); side = unit(p[30] - p[21]); front = np.cross(side, up); front *= np.sign(front @ (p[5] - p[10])); c = p.mean(0); M = np.array([up, front, side])
    core = lambda i, j, x: x - c - M.T @ [np.clip(shape[i, j, 0], -10, 4), .5, 0]; s.grid(c + shape @ M, tex, core)


# ---- bones
LONG = [(-.004, .02, .02, .42), (0, .2, .2, .42), (.012, .62, .6, .40), (.04, .84, .8, .32), (.08, 1.04, .84, .16), (.12, .96, .74, .02), (.18, .74, .62, 0), (.34, .60, .57, 0), (.66, .60, .56, 0), (.82, .74, .64, 0), (.90, 1.02, .82, 0), (.95, 1.12, .94, 0), (.982, .96, .82, 0), (.997, .5, .34, 0), (1., .02, .02, 0)]


def long_bone(s, a, b, R, u, v, sides=10, flip=1):
    """From a (the round head) to b (the two knuckles); R: half the width at the ends; u, v: the strip of the picture."""
    d = unit(b - a); L = np.linalg.norm(b - a); x = unit(np.cross(d, (0, 0, 1.))) * flip; y = np.cross(d, x); t = np.arange(sides + 1) / sides * 2 * np.pi; rows, tex, mid = [], [], []
    for z, w, h, off in LONG:
        cut = 1 - (.30 if z > .88 else .16 if .02 < z < .1 else 0) * np.exp(-((np.abs(np.sin(t)) - 1) / .22) ** 2); c = a + d * L * z + x * off * R * .8 + y * np.sin(np.pi * z) * L * .018; mid.append(c - d * L * (.02 if z > .97 else -.02 if z < .03 else 0))
        rows.append(c + np.cos(t)[:, None] * x * w * R + (np.sin(t) * cut)[:, None] * y * h * R); tex.append(np.c_[u[0] + (u[1] - u[0]) * (.5 + .46 * np.cos(t)), np.full(len(t), v[0] + (v[1] - v[0]) * z)])
    s.grid(rows, tex, lambda i, j, p: p - mid[i])


def finger(s, pts, r, u, n=9):
    """Three joints: thick at the joints, thin between them, thin at the tip."""
    line = smooth(pts, n); k = np.linspace(0, 1, n); w = r * (1.05 - .35 * k) * (1 + .28 * np.cos(k * 6 * np.pi)); w[-1] *= .35; along = np.gradient(line, axis=0); t = np.arange(6) / 5 * 2 * np.pi; rows, tex = [], []
    for p, d, e, f in zip(line, along, w, k): x = unit(np.cross(unit(d), (.2, .1, 1.))); y = np.cross(unit(d), x); rows.append(p + np.cos(t)[:, None] * x * e + np.sin(t)[:, None] * y * e); tex.append(np.c_[u + .017 * np.cos(t), np.full(6, .675 + .27 * f)])
    s.grid(rows, tex, lambda i, j, p: p - line[i])


def hand(s, wrist, knuckle, tip, wide, r):
    """wide: from the first knuckle to the last."""
    for k, e in enumerate((-.5, -.17, .17, .5)): a = knuckle + wide * e; long = (.86, 1., .96, .78)[k]; b = tip + wide * e * .8; b = a + (b - a) * long; finger(s, [wrist + wide * e * .42, a, a + (b - a) * .5 + unit(a - wrist) * r * .9, b], r, .565 + .034 * k)
    a = wrist - wide * .3; b = a + (tip - knuckle) * .42 - wide * .42 + (knuckle - wrist) * .3; finger(s, [a, (a + b) / 2 - wide * .12, b], r * 1.1, .62, 7)


def vertebrae(s, a, b, r=2.9):
    """The neck and the small of the back."""
    d = unit(b - a); n = 2 * max(2, int(round(np.linalg.norm(b - a) / 4))) + 1; x = unit(np.cross(d, (.2, .9, .1))); y = np.cross(d, x); t = np.arange(8) / 7 * 2 * np.pi; z = np.linspace(0, 1, n); mid = a + (b - a) * z[:, None]
    s.grid([[c + (x * np.cos(k) + y * np.sin(k)) * (r, r * .66)[i % 2] for k in t] for i, c in enumerate(mid)], [[(.785 + .028 * np.cos(k), .12 + .34 * v) for k in t] for v in z], lambda i, j, p: p - mid[i])


def rods(s, up, front):
    """Round sticks of bone along a line, a little flat."""
    def rod(line, r, sides=5, v=(.16, .42), flat=.7):
        line = np.array(line); r = np.broadcast_to(r, len(line)); along = np.gradient(line, axis=0); t = np.arange(sides + 1) / sides * 2 * np.pi; rows, tex = [], []
        for k, (q, d, e) in enumerate(zip(line, along, r)): x = unit(np.cross(unit(d), up if abs(unit(d) @ up) < .9 else front)); y = np.cross(unit(d), x); rows.append(q + (np.cos(t)[:, None] * x * flat + np.sin(t)[:, None] * y) * e); tex.append(np.c_[.785 + .028 * np.sin(t), np.full(sides + 1, np.interp(k, (0, len(line) - 1), v))])
        s.grid(rows, tex, lambda i, j, x: x - line[i])
    return rod


def hips(s, p):
    """p: the points of the old hip box.  Two wings with a thick rim, the rings below them, and the sacrum."""
    up = unit(p[[19, 21]].mean(0) - p[[18, 23]].mean(0)); side = p[17] - p[22]; side = unit(side - up * (side @ up)); front = np.cross(up, side); front *= np.sign(front @ (p[14] - p[7])); c = p[[17, 22, 18, 23, 19, 21]].mean(0); at = lambda u, l, f: c + up * u + side * l + front * f; rod = rods(s, up, front)
    f = np.linspace(0, 1, 9); t = np.array([0, .3, .6, .85, 1.]); way = np.r_[t, t[::-1]]; out = np.r_[np.ones(5), -np.ones(5)]
    for e in (-1, 1):
        rows, tex = [], []
        for x in f:
            top = np.array([5 + 9.5 * np.sin(np.pi * (.14 + .68 * x)), np.interp(x, (0, .25, .6, 1), (3.6, 11.5, 17.5, 15.5)), np.interp(x, (0, .5, 1), (-7.5, -4, 6.5))]); low = np.array([np.interp(x, (0, .5, 1), (0, -4, -5)), np.interp(x, (0, 1), (4.2, 11.5)), np.interp(x, (0, 1), (-7, 3))]); row = []
            for h, o in zip(way, out): q = low * (1 - h) + top * h; thick = .5 + .9 * h ** 4 + .9 * (1 - h) ** 2; q[1] += 1.6 * np.sin(np.pi * h) + o * thick * .9; q[2] -= o * thick * .45 * (1 - x); row.append(at(q[0] + (.5 if h == 1 else 0), e * q[1], q[2]))
            rows.append(row + row[:1]); tex.append([(.776 - .022 * h, .18 + .2 * x) for h in way] + [(.776, .18 + .2 * x)])
        s.grid(rows, tex, lambda i, j, x: x - np.mean(rows[i], 0))
        rod([at(-3, e * 9, 1), at(-5, e * 12, 1), at(-5.5, e * 14.5, 1)], [3.6, 4.0, 3.2], 8, flat=1)                          # the socket
        rod([at(-5, e * 11, 3), at(-6.5, e * 6.5, 6.5), at(-8.5, e * 1.2, 8)], [1.9, 1.5, 2.0], 6)
        rod([at(-6, e * 11, -1), at(-11, e * 10, -2), at(-14.5, e * 7.5, 0), at(-12.5, e * 4, 5), at(-9.5, e * 1.2, 7.8)], [2.0, 1.9, 2.1, 1.4, 1.5], 6)
    rod([at(8, 0, -6.5), at(5, 0, -7.5), at(2, 0, -8.3), at(-1, 0, -8.8), at(-4, 0, -8.6), at(-7, 0, -7.4), at(-10, 0, -5)], [2.4, 3.1, 2.8, 2.5, 2.0, 1.4, .3], 8, flat=1.9)


def chest(s, p):
    """p: the points of the old box; up the spine, to the side and to the front."""
    c = p.mean(0); up = unit(p[[10, 28]].mean(0) - p[[0, 5]].mean(0)); side = p[29] - p[27]; side = unit(side - up * (side @ up)); front = np.cross(up, side); front *= np.sign(front @ (p[18] - p[7])); at = lambda u, l, f: c + up * u + side * l + front * f
    wide = lambda u: np.interp(u, (-14, -6, 3, 12, 20), (12.5, 17.0, 18.6, 17.0, 10.5)); deep = lambda u: np.interp(u, (-14, -4, 5, 14, 20), (8.0, 12.5, 13.6, 10.5, 7.5))
    rod = rods(s, up, front)
    for k, u in enumerate(np.linspace(17.5, -11.5, 6)):      # the ribs run down to the front; the last two end free
        a = np.linspace(.10, (.97 if k < 4 else .74 if k == 4 else .6) * np.pi, 10)
        for e in (-1, 1): rod([at(u + 3.5 - 7.5 * x / np.pi, e * wide(u) * np.sin(x) ** .8, -9.5 * np.cos(x) if x < np.pi / 2 else -deep(u) * np.cos(x)) for x in a], np.r_[1.5, np.full(8, 1.3), 1.15 if k < 4 else .4])
    rod([at(u, 0, deep(u) + .3) for u in (16, 14, 9, 4, -1, -5, -8)], [1.2, 3.2, 2.2, 2.4, 2.5, 1.8, .3], 6)      # the breastbone
    z = np.linspace(24, -19, 23); rod([at(u, 0, -9.8 + 1.6 * np.sin(u / 9)) for u in z], [(2.9, 1.9)[i % 2] for i in range(len(z))], 7, (.1, .48))     # the spine
    for e in (-1, 1): rod([at(15, e * 2.5, 9.8), at(17, e * 8, 9.0), at(18, e * 13.5, 4.5), at(17.5, e * 17.5, -.5)], (1.3, 1.1, 1.1, 1.6))     # the collarbones


def bones(q, B):
    """Every loose piece of the mesh is known by how many points it has."""
    old = list(q.v), list(q.n), list(q.t); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); todo = []; shape, tex = head()
    for f in pieces(q, P): i = sorted({k for x in f for k in x[0][:3]}); uv = {a: q.t[c][0] for x in f for a, c in zip(x[0][:3], x[2][:3])}; todo.append((i, P[i], min(uv.values()), f))
    s = Skin(q, B[q.v[0][0]], q.v[0][0])
    def on(*ids): b = [old[0][i][0] for i in ids]; s.bone = max(sorted(set(b)), key=b.count); s.R, s.o = B[s.bone][:3, :3], B[s.bone][:3, 3]
    for k, (ids, p, u, f) in enumerate(todo):
        mean = lambda *i: p[list(i)].mean(0); flip = (-1) ** k; on(*ids); part = lambda a, b: on(*ids[a:b])
        if len(p) == 42: one_skull(s, p, shape, tex)
        elif len(p) == 33: chest(s, p)
        elif len(p) == 24: hips(s, p)
        elif len(p) == 18 and u < .8: a, b = p[0], mean(13, 14, 15, 16); long_bone(s, a, b + unit(b - a) * 3, 4.9, (.735, .825), (.49, .03), flip=flip)
        elif len(p) == 18: a, b = p[0], mean(13, 14, 15, 16); long_bone(s, a, b + unit(b - a) * 2.5, 4.3, (.90, .985), (.51, .02), flip=flip)
        elif len(p) == 20: part(11, 20); w, far = mean(6, 7, 8, 9), p[19]; long_bone(s, far, w, 5.4, (.745, .84), (.48, .77), flip=flip); part(0, 6); hand(s, w, mean(0, 1, 2), mean(3, 4, 5), (p[1] - p[0]) * .9, 1.45)
        elif len(p) == 23: part(11, 20); w, far = mean(4, 5, 7, 9), p[19]; long_bone(s, far, w, 4.6, (.90, .985), (.46, .61), flip=flip); part(0, 4); hand(s, w, mean(3, 6, 8, 10), mean(0, 1, 2), (p[6] - p[10]) * 1.35, 1.25)
        elif len(p) == 8: a, b = mean(0, 3, 5, 7), mean(1, 2, 4, 6); vertebrae(s, a - (b - a) * .12, b + (b - a) * .12)
        else:                                                # anything else stays
            new = {}
            for x in f:
                for i, j, t in zip(*(y[:3] for y in x[:3])):
                    if (i, j, t) not in new: on(i); new[i, j, t] = s.point(P[i], s.R @ old[1][j][2:5], old[2][t][:2])
                q.f.append((tuple(new[y] for y in zip(*(y[:3] for y in x[:3]))),) * 3 + (b'',))


WALK = ('effect/model/Skeleton01/Skeleton01', 'effect/model/Skeleton02/Skeleton02', 'effect/model/Skeleton03/Skeleton03')     # the skeletons that fight; their armour is rounded


def make(content, what):
    folder, name = os.path.split(what); m = bmd.load(find(os.path.join(content, folder), name + '.bmd')); bare = [q for q in m.meshes if q.file.lower().split('.')[0] in ('bons', 'bons2')] if what in WALK else [q for q in m.meshes if q.file.lower().startswith('bons')]
    if what in WALK: rest = m.meshes; m.meshes = [q for q in rest if not any(q is x for x in bare)]; detail.refine(m); m.meshes = rest
    B = [np.array(b) for b in detail.pose(m)]
    for q in bare: bones(q, B)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for what in sys.argv[3:] or [*('map/%s/objects/Object%02d' % (k, n) for k in MODELS for n in MODELS[k]), *WALK]:
        m = make(content, what); os.makedirs(os.path.join(out, os.path.dirname(what)), exist_ok=True); bmd.save(m, os.path.join(out, what + '.bmd')); print(what, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
