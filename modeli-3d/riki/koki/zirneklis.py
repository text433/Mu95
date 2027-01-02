"""zirneklis.py <Content> <out Content>: the Spider of Lorencia (monster/10-Spider).

Its legs were flat crossed cards with a picture of fur and the body a cone with corners.  Now every leg is
a round limb with thick joints and a pointed foot, with fur standing out round it, the body has a round
abdomen, a waist and a head with eyes, and the two fangs are bent and sharp.  Every part keeps its bone, so
it walks as before; the pictures are the game's own, so the colours do not change.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from ozols import find
from zimes import smooth
unit = detail.unit
rg = np.random.default_rng(5)
LEGS = {5: 7, 21: 23, 1: 3, 17: 19, 9: 11, 13: 15}          # thigh bone: shin bone


def on(s, B, bone): s.bone, s.R, s.o = bone, B[bone][:3, :3], B[bone][:3, 3]


def poses(m):
    """The bones in every key of every action."""
    out = []
    for a in range(len(m.actions)):
        for k in range(min(len(b.act[a][0]) for b in m.bones if not b.dummy and b.act)):
            B = []
            for b in m.bones:
                if b.dummy or not b.act: B.append(np.eye(4)); continue
                h = detail.euler_matrix(b.act[a][0][k], b.act[a][1][k]); B.append(B[b.parent] @ h if 0 <= b.parent < len(B) else h)
            out.append(np.array(B))
    return np.array(out)


def tube(s, B, line, r, bone, v, sides=7, u=(.28, .72)):
    """A round limb; bone[i] = the bone of ring i.  The picture goes half round and back, so there is no seam."""
    line = np.array(line, float); along = np.gradient(line, axis=0); t = np.arange(sides + 1) / sides * 2 * np.pi; rows, normals = [], []; slope = np.gradient(np.array(r, float)) / (np.linalg.norm(along, axis=1) + 1e-9); x = None
    for p, d, e, g in zip(line, along, r, slope):
        d = unit(d); x = unit(np.cross(d, (0, 1, 0))) if x is None else unit(x - d * (x @ d)); y = np.cross(d, x); o = np.cos(t)[:, None] * x + np.sin(t)[:, None] * y; rows.append(p + o * e); normals.append(o - d * np.clip(g, -1.5, 1.5))
    k = []
    for i in range(len(line)):
        on(s, B, bone[i]); k.append([s.point(rows[i][j], normals[i][j], (u[0] + (u[1] - u[0]) * abs(1 - 2 * j / sides), v[i])) for j in range(sides + 1)])
    for i in range(len(line) - 1):
        for j in range(sides): s.face(k[i][j], k[i][j + 1], k[i + 1][j + 1]); s.face(k[i][j], k[i + 1][j + 1], k[i + 1][j])


def fur(s, B, line, r, wide, bone, v, cards=6, turn=0.):
    """Cards of fur that stand out of a limb and lean to its end: the edge of the picture is the ends of the hair."""
    line = np.array(line, float); along = np.gradient(line, axis=0); x = None; rows = []
    for p, d, e in zip(line, along, r):
        d = unit(d); x = unit(np.cross(d, (0, 1, 0))) if x is None else unit(x - d * (x @ d)); y = np.cross(d, x); rows.append((p, d, x, y, e))
    for c in range(cards):
        a = turn + c / cards * 2 * np.pi; k = []; e = (-1) ** c
        for i, (p, d, x, y, q) in enumerate(rows):
            o = np.cos(a) * x + np.sin(a) * y; on(s, B, bone[i]); n = unit(o + d * .2); w = wide[i]; k.append((s.point(p + o * q * .5, n, (.5 - .16 * e, v[i])), s.point(p + o * (q + w) + d * w * .35, n, (.5 - .5 * e, v[i]))))
        for i in range(len(rows) - 1):
            for f in ((k[i][0], k[i][1], k[i + 1][1]), (k[i][0], k[i + 1][1], k[i + 1][0])): s.q.f.append((f,) * 3 + (b'',))


def leg(s, B, all_, P, hip, shin):
    """The six cards of the old leg give its line: hip, knee, ankle, foot."""
    mid = lambda *i: P[list(i)].mean(0); a, k1, k2, f = P
    own = [np.linalg.inv(B[b]) for b in range(len(B))]
    def best(p, q, t):                                      # the bone that keeps a ring of the shin nearest to the line
        want = (all_[:, hip] @ (own[hip] @ [*p, 1])) * (1 - t) + (all_[:, shin] @ (own[shin] @ [*q, 1])) * t; x = [*(p * (1 - t) + q * t), 1]
        return min((hip, hip + (1 if hip < 17 else -1), shin), key=lambda b: np.linalg.norm((all_[:, b] @ (own[b] @ x) - want)[:, :3], axis=1).mean())
    body = B[hip][:3, 3]; start = body * .6 + a * .4
    t1 = np.linspace(0, 1, 5); t2 = t1[1:]; t3 = t1[1:]
    up = lambda p, q, t, h: p * (1 - t) + q * t + np.array([0, 0, h]) * np.sin(np.pi * t)
    line = [up(start, k1, t, 3.5) for t in t1] + [up(k1, k2, t, 2.5) for t in t2] + [up(k2, f, t, 0) for t in t3]
    bone = [hip] * 5 + [best(k1, k2, t) for t in t2[:-1]] + [shin] * 5
    r = [5.6, 6.7, 6.1, 5.1, 5.9] + [5.3, 5.0, 4.1, 4.6] + [3.8, 3.1, 2.1, .25]
    for lo, hi in ((0, 5), (4, 9), (8, 13)):
        vv = np.linspace(.02, .98, hi - lo); tube(s, B, line[lo:hi], r[lo:hi], bone[lo:hi], vv)
        w = [np.interp(x, (0, .15, .8, 1), (1, 6.5, 6.5, 4) if hi < 13 else (2, 5.5, 4, 1)) for x in np.linspace(0, 1, hi - lo)]
        pick = list(range(0, hi - lo, 2)); fur(s, B, np.array(line[lo:hi])[pick], np.array(r[lo:hi])[pick], np.array(w)[pick], np.array(bone[lo:hi])[pick], vv[pick], turn=lo * .3)


def legs(q, B, all_):
    """Three pairs of crossed cards a leg; the four middles of their ends are the line of the leg."""
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); by = [v[0] for v in q.v]; lines = []
    for n in range(0, len(P), 24):
        p, b = P[n:n + 24], by[n:n + 24]; hip = next(x for x in b if x in LEGS); shin = LEGS[hip]; c = B[0][:3, 3]; far = np.abs(p[:, 0] - c[0])
        one, two, three = range(0, 8), range(8, 16), range(16, 24)
        half = lambda ids, key: (sorted(ids, key=key)[:4], sorted(ids, key=key)[4:])
        a, k = half(one, lambda i: far[i]); k1, k2 = [i for i in two if b[i] == hip], [i for i in two if b[i] == shin]; foot, top = half(three, lambda i: p[i][2])
        m = lambda i: p[list(i)].mean(0); lines.append((np.array([m(a), (m(k) + m(k1)) / 2, (m(k2) + m(top)) / 2, m(foot)]), hip, shin))
    s = Skin(q, B[0], 0)
    for L, hip, shin in lines: leg(s, B, all_, L, hip, shin)
    return s


def hull(y):
    """Half width, height of the top and of the bottom of the body at y (the head is at -y)."""
    Y = (-68, -66, -60, -50, -40, -30, -22, -16, -8, 4, 18, 32, 46, 58, 68, 75, 79, 80)
    return (np.interp(y, Y, (.5, 7, 15, 21, 24, 23.5, 19, 16.5, 23, 33, 41, 44, 42, 35, 24, 13, 5, .5)),
            np.interp(y, Y, (84, 91, 98, 103, 105, 104, 99, 95, 101, 110, 116, 118, 116, 110, 101, 92, 84, 79)),
            np.interp(y, Y, (82, 76, 68, 61, 57, 55, 56, 58, 54, 47, 42, 41, 43, 48, 56, 65, 73, 78)))


def body(q, B):
    s = Skin(q, B[0], 0); u = lambda x: .5 + x / 116; v = lambda y: float(np.interp(y, (-68, -22, -10, 22, 80), (.97, .66, .58, .42, .03)))
    ys = np.array([-68, -66, -61, -53, -44, -34, -26, -20, -16, -11, -3, 8, 20, 33, 46, 58, 68, 75, 79, 80]); raw = np.array([hull(y) for y in ys]); raw[1:-1] = (raw[:-2] + 2 * raw[1:-1] + raw[2:]) / 4
    sides = 18; t = np.arange(sides + 1) / sides * 2 * np.pi; rows, tex = [], []
    for y, (w, hi, lo) in zip(ys, raw):
        c, h = (hi + lo) / 2, (hi - lo) / 2; back = np.clip((y + 8) / 20, 0, 1); k = 1 + back * .018 * np.cos(t * 6) * np.cos(y * .33); dent = 1 - .10 * np.exp(-(np.angle(np.exp(1j * (t - np.pi / 2))) / .22) ** 2) * np.exp(-((y + 36) / 9) ** 2)
        x, z = np.cos(t) * w * k, c + np.sin(t) * h * k * dent; rows.append(np.c_[x, np.full(sides + 1, y), z]); rows[-1][-1] = rows[-1][0]; tex.append([(u(a), v(y)) for a in x])
    s.grid(rows, tex, lambda i, j, p: p - [0, p[1] * .9, (raw[i][1] + raw[i][2]) / 2] if 0 < i < len(ys) - 1 else np.array([0, np.sign(p[1]), 0]))
    def ball(c, r, uv, d=(0, -1, .3)):
        d = unit(np.array(d, float)); a = unit(np.cross(d, (0, 0, 1))); b = np.cross(a, d); T = np.arange(7) / 6 * 2 * np.pi; f = np.linspace(.02, 1.9, 4); R = [[c + r * (np.cos(x) * d + np.sin(x) * (np.cos(y) * a + np.sin(y) * b)) for y in T] for x in f]
        for row in R: row[-1] = row[0]
        s.grid(R, [[uv] * 7 for _ in f], lambda i, j, p: p - c)
    for e in (-1, 1):                                       # eyes: two big ones in front, two small ones above
        for x, y, z, r in ((6.5, -64, 93, 3.0), (11.5, -59, 94, 2.0), (5, -58, 99, 1.8), (13.5, -53, 99, 1.6)): ball(np.array([e * x, y, z]), r * .85, (.5, .70), (e * .5, -1, .35))
    for e, bone in ((-1, 9), (1, 13)):                        # the fangs: bent, thick at the head, a point at the end
        line = smooth([(e * 15, -42, 88), (e * 20, -52, 101), (e * 21, -64, 118), (e * 20, -74, 124), (e * 20, -82, 115), (e * 19.5, -89, 98), (e * 18.5, -94, 75)], 11)
        r = np.interp(np.linspace(0, 1, 11), (0, .15, .42, .5, .58, .8, 1), (7.5, 7, 6, 6.8, 5.6, 3.6, .25)); b = [0 if i < 4 else bone for i in range(11)]; tube(s, B, line, r, b, np.linspace(.30, .48, 11), 8, (.14, .32))
    on(s, B, 0); return s


def tufts(s, B):
    """Short fur on the abdomen and round the waist."""
    on(s, B, 0); ys = np.arange(-50, 76, 9.)
    for row, y in enumerate(ys):
        w, hi, lo = hull(y); c, h = (hi + lo) / 2, (hi - lo) / 2; n = 11 if y > 0 else 8
        for j in range(n):
            a = np.pi * (-.12 + 1.24 * (j + .5 * (row % 2)) / (n - .5)) + rg.normal(0, .04); p = np.array([np.cos(a) * w, y + rg.normal(0, 1.5), c + np.sin(a) * h]); o = unit(np.array([np.cos(a) / w, 0, np.sin(a) / h])); o[1] = (y - 20) / 110; o = unit(o)
            d = unit(np.array([0, 1, 0]) - o * o[1]); side = np.cross(o, d); l, half = rg.uniform(7, 10), rg.uniform(4.5, 6); e = rg.choice((-1, 1)); v0 = rg.choice((.03, .72)); tip = p + o * l * .75 + d * l * .8
            k = [s.point(x, unit(o + .3 * d), t) for x, t in ((p - side * half - o, (.5 - .22 * e, v0)), (p + side * half - o, (.5 - .22 * e, v0 + .2)), (tip + side * half, (.5 - .5 * e, v0 + .2)), (tip - side * half, (.5 - .5 * e, v0)))]
            for f in ((k[0], k[1], k[2]), (k[0], k[2], k[3])): s.q.f.append((f,) * 3 + (b'',))


def make(content):
    m = bmd.load(find(os.path.join(content, 'monster', '10-Spider'), 'Monster10.bmd')); B = [np.array(b) for b in detail.pose(m)]; all_ = poses(m)
    body(m.meshes[0], B); tufts(legs(m.meshes[1], B, all_), B); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; m = make(content); folder = os.path.join(out, 'monster', '10-Spider'); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, 'Monster10.bmd')); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
