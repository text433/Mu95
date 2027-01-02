"""nastinieki.py <Content> <out Content>: the pack animals of the merchants in Lorencia: the goat with the fruit baskets (MerchantAnimal02) and the striped
beast with the crates and the canopy (MerchantAnimal01).

The baskets are woven: every strand goes in front of one stake and behind the next, with a plaited rim and real fruit and leaves on top.
The goat has a coat of hair, long under the belly and at the chin, and ringed horns.  The beast has
its striped fur, and its crates are made of boards held by battens.  Every part moves with its own bone and takes its colour from the
same place of the picture as before.
"""
import copy, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts
from shapely.geometry import box
from apali import pieces
from celms import Skin
from devmajas import prism
from kazoks import locks, picture
from laudis import space, sub
from muskuli import swell
from ozols import MAP, find
from smede import add
unit = detail.unit
# places in the goat's picture: u0, v0, u1, v1
FACE, HORN, BASKET, FRUIT, BOARDS = (0, .27, .13, .47), (.16, .03, .48, .31), (.47, 0, 1, .29), (0, 0, .25, .24), (0, .65, .415, .94); HOOVES = (.35, .93, .5, 1), (.70, .93, .86, 1)
RED = [(.089, .098, .021), (.091, .167, .022), (.194, .091, .020), (.128, .051, .018), (.166, .146, .013), (.136, .094, .012), (.137, .190, .014)]; GREEN = [(.05, .06), (.17, .05), (.045, .13), (.20, .145), (.17, .19), (.075, .045)]


def basket(q, bone, B, c, turn, shape, rg, rows=13, stakes=17):
    """shape: heights and half widths of the old basket from its bottom to its rim."""
    o = copy.copy(q); s = Skin(o, B[bone], bone); z0, z1 = shape[0][0], shape[-1][0]; f = np.polyfit(*np.array(shape).T, len(shape) - 1); tall = z1 - z0; wide = lambda z: np.interp(z, *np.array(shape).T) * .35 + .65 * np.maximum(np.polyval(f, z), 0); cols = stakes * 3; a = np.arange(cols + 1) / cols * 2 * np.pi
    u = .482 + .516 * np.arange(cols + 1) / cols; place = lambda a, r, z: np.c_[c[0] + np.cos(np.pi / 2 + turn * a) * r, c[1] + np.sin(np.pi / 2 + turn * a) * r, np.full(len(a), z)]; P, T = [], []; low = z0 + tall * .06
    for k in range(rows):                                    # strands: round, and in front of every second stake
        for part in (.06, .5, .94):
            z = low + (z1 - low) * (k + part) / rows; r = wide(z) + (.8 if part == .5 else -.5) + .9 * np.cos(a * stakes + np.pi * k) * (1 if part == .5 else .45); P.append(place(a, r, z)); T.append(np.c_[u, np.full(cols + 1, np.interp(z, (z0, z1), (.262, .012)))])
    P.insert(0, place(a, np.full(cols + 1, .5), low - .4)); T.insert(0, np.c_[u, np.full(cols + 1, .266)]); mid = np.array([*c[:2], 0]); s.grid(P, T, lambda i, j, p: p - mid - [0, 0, p[2] + .1])
    for k in range(2):                                       # the rim: two canes twisted round each other
        b = np.linspace(0, 2 * np.pi, 49); w = b * 12 + np.pi * k; r = shape[-1][1] + .2 + 1.1 * np.cos(w); line = np.c_[c[0] + np.cos(b) * r, c[1] + np.sin(b) * r, z1 + .4 + 1.1 * np.sin(w)]; s.limb(line, [1.45] * 49, 5, (.49, .62), (.012, .05))
    R = shape[-1][1] - 2.2; n = 15; spots = []               # the fruit, in a heap
    for k in range(n):
        d = R * .80 * np.sqrt((k + .3) / n); w = k * 2.39996 + rg.uniform(-.2, .2); size = rg.uniform(4.6, 6.4); spots.append(np.array([c[0] + np.cos(w) * d, c[1] + np.sin(w) * d, z1 - 2. + 9.5 * (1 - (d / R) ** 2) + rg.uniform(-.6, .8), size]))
    b, e = np.arange(9) / 8 * 2 * np.pi, np.linspace(0, np.pi, 6)
    for k, (x, y, z, size) in enumerate(spots):
        t = RED[rg.integers(4) if rg.random() < .9 else rg.integers(4, 7)]; axis = unit(rg.normal(0, .3, 3) + [0, 0, 1]); g = unit(np.cross(axis, (1, .2, .1))); h = np.cross(axis, g); ball = np.array([[x, y, z] + size * (np.sin(i) * (np.cos(b)[:, None] * g + np.sin(b)[:, None] * h) + np.cos(i) * (.93 - .10 * (i == 0)) * axis) for i in e])
        d = (ball - [x, y, z]) / size; s.grid(ball, np.stack([t[0] + d[..., 0] * t[2] * .55 - .003, t[1] - d[..., 1] * t[2] * .5 + .007], 2), lambda i, j, p: p - [x, y, z])
    for k in range(26):                                      # leaves between it and over the rim
        w = k * 2 * np.pi / 26 + rg.uniform(-.15, .15); d = R * rg.uniform(.35, .98); out = np.array([np.cos(w), np.sin(w), 0]); root = np.array([c[0], c[1], z1 + 7. * (1 - (d / R) ** 2)]) + out * d * .75; go = unit(out + [0, 0, rg.uniform(.05, .8)] + rg.normal(0, .25, 3)); side = unit(np.cross(go, (0, 0, 1))); up = np.cross(side, go); up *= np.sign(up[2]) or 1; l, h = rg.uniform(8, 12), rg.uniform(2.4, 3.4); g = np.array(GREEN[rg.integers(len(GREEN))])
        row = lambda m, half, lift: [root + go * l * m + side * half * x + up * (lift + .7 * abs(x)) for x in (-1, 0, 1)]; rows_ = [row(0, .3, 0), row(.35, h, 1.1), row(.72, h * .8, .7), row(1, .1, -1.)]; uv = [[(g[0] + .016 * x, g[1] + .035 * (m - .5)) for x in (-1, 0, 1)] for m in (0, .35, .72, 1)]
        s.grid(rows_, uv, lambda i, j, p: up); s.grid([[p - up * .12 for p in r] for r in rows_], uv, lambda i, j, p: -up)
    bed = np.array([place(a[::3], r, z) for r, z in ((R + 1.5, z1 - 2.5), (R * .6, z1 + 2.5), (.5, z1 + 5.))]); s.grid(bed, [[(.112 + np.cos(x) * r * .5, .112 - np.sin(x) * r * .5) for x in a[::3]] for r in (.19, .12, .0)], lambda i, j, p: np.array([0, 0, 1.])); return o


def goat(content):
    folder = os.path.join(content, MAP); m = bmd.load(find(folder, 'MerchantAnimal02.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = space(q, B); im = picture(folder, 'merchant_moster_b01'); rg = np.random.default_rng(7); new, gone = [], set()
    for g in pieces(q, P):
        S = {i: q.t[t][:2] for f in g for i, t in zip(f[0], f[2]) if q.t[t][0] > .47}; ids = sorted({i for f in g for i in f[0]})
        if len(g) != 48: continue
        c = (P[ids].min(0) + P[ids].max(0)) / 2; r = np.hypot(*(P[ids] - c)[:, :2].T); z = P[ids][:, 2]; levels = sorted({round(float(x), 1) for x in z})[:-1]; shape = [(l, float(r[abs(z - l) < .3].max())) for l in levels]
        first, second = (next(i for i, t in S.items() if abs(t[0] - u) < .004 and t[1] < .01) for u in (.546, .611)); angle = [np.arctan2(*(P[i] - c)[1::-1]) for i in (first, second)]; turn = 1 if (angle[1] - angle[0]) % (2 * np.pi) < np.pi else -1; new.append(basket(q, q.v[ids[0]][0], B, c, turn, shape, rg)); gone.update(id(f) for f in g)
    k = sub(q, [f for f in q.f if id(f) not in gone]); q.v, q.n, q.t, q.f = k.v, k.n, k.t, k.f; detail.refine(m)
    y, x = np.mgrid[0:256, 0:256] / 256.; a, b = np.array([.19, .30]), np.array([.47, .05]); d = (b - a) / np.linalg.norm(b - a); along = (x - a[0]) * d[0] + (y - a[1]) * d[1]; horn = (x > HORN[0]) & (x < HORN[2]) & (y > HORN[1]) & (y < .30 - .0 * x); H = np.where(horn & (along < .30), (abs(np.sin(along * np.pi * 34)) ** .6 * 2 - 1) * np.clip(1.2 - along * 3, .2, 1), 0)
    swell(q, B, H, {None: .8}, 3.2, 4, (), .2, flat=.01); body = copy.copy(q); body.v, body.n, body.t, body.f = (list(w) for w in (q.v, q.n, q.t, q.f)); fur = lambda c: c.min(-1) > 60; bald = (FACE, HORN, BASKET, FRUIT, BOARDS, (.16, .27, .24, .36), *HOOVES); legs = (.40, .84, .50, 1), (.72, .84, .92, 1)
    n = locks(q, B, im, fur, bald, legs, 7.5, 2.2, 4.2, .12, .45); other = lambda u0, v0, u1, v1: ((0, 0, u0, 1), (u1, 0, 1, 1), (u0, 0, u1, v0), (u0, v1, u1, 1))
    for box, long in (((.46, .68, .75, .84), 17.), ((0, .44, .11, .56), 15.)):
        o = copy.copy(body); o.v, o.n, o.t, o.f = (list(w) for w in (body.v, body.n, body.t, body.f)); start = len(o.f); n += locks(o, B, im, lambda c: c.max(-1) > 55, other(*box), (), long, 2.4, 3.6, .10, .7); o.f = o.f[start:]; add(q, o)
    for o in new: add(q, o)
    print('locks', n, 'faces', len(q.f), 'points', len(q.v)); return m


# the same for the beast: the roll, the lamp, the iron, the saddle, the crate, the tusk, the face with its ear, the wood, the trunk and the claws
BARE = (0, 0, .38, .21), (.13, .12, .26, .32), (.39, .02, .47, .14), (.52, 0, .68, .46), (.55, .36, .65, .92), (.74, 0, 1, .20), (0, .27, .17, .36), (0, .34, .10, .54), (.13, .34, .24, .47), (0, .62, .18, .93), (.15, .66, .24, .82), (.25, .67, .38, .87), (0, .90, .28, 1), (.53, .72, .78, 1), (.28, .90, .5, 1), (.8, .90, 1, 1)


def crate(m, q, B, faces):
    o = sub(q, faces); k = copy.copy(m); k.meshes = [o]; r = jumts.Roof(o, B)
    for g in jumts.groups(k, B, q.file.lower()):
        u0, v0, u1, v1 = g['shape'].bounds; wide, high = np.linalg.norm(g['M'][0]) * (u1 - u0), np.linalg.norm(g['M'][1]) * (v1 - v0); flip = high > wide; n = max(int(round(min(wide, high) / 15)), 2); part = lambda a, b, c, d: box(u0 + (u1 - u0) * a, v0 + (v1 - v0) * b, u0 + (u1 - u0) * c, v0 + (v1 - v0) * d); way = lambda a, b, c, d: part(b, a, d, c) if flip else part(a, b, c, d)
        for i in range(n): prism(r, g, way(0, (i + .02) / n, 1, (i + .98) / n), 1.5 + .5 * (i % 2), 1.0, flat=.5, plain=True)
        for a in (.10, .78): prism(r, g, way(a, -.01, a + .12, 1.01), 3.8, 1.0, flat=.5, plain=True)
    o.t = [(u, min(v, .155)) if u > .7 else (min(max(u, .15), .24), min(max(v, .145), .30)) for u, v in (x[:2] for x in o.t)]; return o


def beast(content):
    folder = os.path.join(content, MAP); m = bmd.load(find(folder, 'MerchantAnimal01.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = space(q, B); im = picture(folder, 'merchant_moster_a01'); new, gone = [], set()
    for g in pieces(q, P):
        if len(g) == 12 and {q.v[i][0] for f in g for i in f[0]} == {4}: new.append(crate(m, q, B, g)); gone.update(id(f) for f in g)
    k = sub(q, [f for f in q.f if id(f) not in gone]); q.v, q.n, q.t, q.f = k.v, k.n, k.t, k.f; detail.refine(m)
    n = locks(q, B, im, lambda c: c.max(-1) > 42, BARE, ((.28, .80, .5, 1), (.8, .8, 1, 1), (0, .5, .2, .66)), 17., 3.8, 7.0, .34, .4)
    for o in new: add(q, o)
    print('locks', n, 'faces', len(q.f), 'points', len(q.v)); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name, make in (('MerchantAnimal02', goat), ('MerchantAnimal01', beast)):
        if not sys.argv[3:] or name in sys.argv[3:]: m = make(content); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
