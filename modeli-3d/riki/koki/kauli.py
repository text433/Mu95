"""kauli.py <Content> <out Content> [Object47 Object48]: the skulls (Object47) and the bones (Object48) on the floors of the Dungeon.

A skull was a smooth egg with a face painted on it and a bone was a square stick.  Now the eyes, the nose and the temples are hollow, the brow,
the cheekbones and the jaw stand out, and they stand where the old picture shows them.  Every bone has its round head and its two knuckles, and the
hands have five fingers with joints.  Places, sizes, turns and the picture stay.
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
HOME = os.path.join('map', '01-Dungeon', 'objects')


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
TURN = np.radians([0, 11, 20, 31, 43, 58, 80, 108, 140, 180]); TURN = np.r_[TURN, 2 * np.pi - TURN[-2:0:-1], 2 * np.pi]


def head():
    """Points (row, column, 3) of the skull and their places in the picture."""
    mid = np.interp(HIGH, (-7, -4, -1.5), (1.6, .4, -2.4)); way = np.c_[0 * TURN, np.cos(TURN), np.sin(TURN)]; t = np.arange(0, 16, .05); rows, tex = [], []
    for h, c in zip(HIGH, mid):
        o = np.array([h, c, 0]); d = skull(o + way[:, None] * t[:, None]); k = (d > 0).argmax(1); rows.append(o + way * np.maximum(t[k], .3)[:, None])
    rows = [np.repeat([[11.15, mid[0] + .6, 0]], len(TURN), 0)] + rows + [np.repeat([[-13.7, 2.2, 0]], len(TURN), 0)]; P = np.array(rows); z = np.abs(P[..., 2]); u = np.sign(P[..., 2]) * (np.minimum(z, 6) + np.maximum(z - 6, 0) * .6)
    T = np.stack([.589 + .0138 * u, .318 + .01216 * (8.9 - P[..., 0])], -1); back = (P[..., 1] < -3.4) & (P[..., 0] > -6); T[back] = np.c_[.589 + .010 * u[back], .300 + .0035 * (11 - P[..., 0][back])]; return P, T


def skulls(m, B):
    q = m.meshes[0]; P = np.array([B[:3] @ [*v[2:5], 1] for v in q.v]); old = [P[sorted({i for x in f for i in x[0][:3]})] for f in pieces(q, P)]; s = Skin(q, B); shape, tex = head()
    for p in old:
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


def bones(m, B):
    q = m.meshes[0]; P = np.array([B[:3] @ [*v[2:5], 1] for v in q.v]); old = []
    for f in pieces(q, P): i = sorted({k for x in f for k in x[0][:3]}); uv = {a: q.t[c][0] for x in f for a, c in zip(x[0][:3], x[2][:3])}; old.append((P[i], min(uv.values())))
    s = Skin(q, B)
    for k, (p, u) in enumerate(old):
        mean = lambda *i: p[list(i)].mean(0); flip = (-1) ** k
        if len(p) == 18 and u < .8: a, b = p[0], mean(13, 14, 15, 16); long_bone(s, a, b + unit(b - a) * 3, 4.9, (.735, .825), (.49, .03), flip=flip)
        elif len(p) == 18: a, b = p[0], mean(13, 14, 15, 16); long_bone(s, a, b + unit(b - a) * 2.5, 4.3, (.90, .985), (.51, .02), flip=flip)
        elif len(p) == 20: w, far = mean(6, 7, 8, 9), p[19]; long_bone(s, far, w, 5.4, (.745, .84), (.48, .77), flip=flip); hand(s, w, mean(0, 1, 2), mean(3, 4, 5), (p[1] - p[0]) * .9, 1.45)
        else: w, far = mean(4, 5, 7, 9), p[19]; long_bone(s, far, w, 4.6, (.90, .985), (.46, .61), flip=flip); hand(s, w, mean(3, 6, 8, 10), mean(0, 1, 2), (p[6] - p[10]) * 1.35, 1.25)


def make(content, name): m = bmd.load(find(os.path.join(content, HOME), name + '.bmd')); {'Object47': skulls, 'Object48': bones}[name](m, np.array(detail.pose(m)[0])); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, HOME); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object47', 'Object48'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
