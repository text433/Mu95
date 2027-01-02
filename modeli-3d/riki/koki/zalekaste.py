"""zalekaste.py <Content> <out Content>: the stone boxes with grass of the Arena (Object23 and Object24, 39 of them).

The grass was a picture on a flat plate: now blades grow out of it in tufts, in the colours of the same place of the picture, and a few bend over the rim.
The sunk ornament and the grooves of the stone were painted: now they are as deep as they look.  Sizes, places and pictures stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import find
from pilsmuri import carved
PLACE = os.path.join('map', '06-Arena', 'objects')
v, u = np.mgrid[:128, :128] / 128 + .5 / 128
ramp = lambda a, b, x: np.clip((x - a) / (b - a), 0, 1)


def ornament(im, wide):
    """Dark is deep, light stands out, only on the stone; the grass stays where it is."""
    L = im @ (.299, .587, .114); stone = ramp(.60, .625, u) * ramp(.525, .55, v) * ramp(0, .02, 1 - v)
    return .6 + stone * np.clip(.45 * (wide(L, 1.1) - wide(L, 8.)) / 20 + .3 * (wide(L, 2.5) - wide(L, 12.)) / 14, -.6, .4)


def grass(q, B, corners, rg, blades=280):
    """Blades on the faces `corners` (points and picture places): two joints each, seen from both sides, lit from above like the plate."""
    area = np.array([np.linalg.norm(np.cross(P[1] - P[0], P[2] - P[0])) for P, T in corners]); R, o = B[0][:3, :3], B[0][:3, 3]; tuft = None
    def point(p, n, t): q.v.append((0, 0, *(R.T @ (p - o)))); q.n.append((0, 0, *(R.T @ detail.unit(n)), 0, 0)); q.t.append((float(t[0]), float(t[1]))); return len(q.v) - 1
    for i in range(blades):
        if i % 4 == 0:
            P, T = corners[rg.choice(len(corners), p=area / area.sum())]; w = rg.dirichlet((1, 1, 1)); tuft = w @ P, w @ T; lean = rg.uniform(0, 2 * np.pi)
        a = lean + rg.normal(0, .9); way = np.array([np.cos(a), np.sin(a), 0]); side = np.array([-way[1], way[0], 0]); foot = tuft[0] + np.r_[rg.normal(0, 3.2, 2), -2.]; h = rg.uniform(20, 38); wide = rg.uniform(1.5, 2.5); bend = rg.uniform(.15, .75) * h
        uv = np.clip(tuft[1] + rg.normal(0, .02, 2), (.02, .07), (.25, .42)); turn = rg.normal(0, .5); along = .035 * np.array([np.sin(turn), -np.cos(turn)]); across = .009 * np.array([np.cos(turn), np.sin(turn)]); k = []
        for s, x in ((0, 1.), (.55, .8)):
            p = foot + [0, 0, h * s * (1 - .12 * s)] + way * bend * s * s; k.append([point(p + side * wide * x * e, np.array([0, 0, 1.]) + .35 * side * e - .25 * way, uv + along * s + across * e) for e in (-1, 1)])
        tip = point(foot + [0, 0, h * .88] + way * bend, np.array([0, 0, 1.]), uv + along)
        for f in ((k[0][0], k[0][1], k[1][1]), (k[0][0], k[1][1], k[1][0]), (k[1][0], k[1][1], tip)): q.f += [((*f,),) * 3 + (b'',), ((*f[::-1],),) * 3 + (b'',)]


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = next(q for q in m.meshes if q.file.lower().startswith('au_05')); corners = []
    for f in q.f:
        P = np.array([B[q.v[i][0]][:3] @ [*q.v[i][2:5], 1] for i in f[0][:3]]); T = np.array([q.t[i][:2] for i in f[2][:3]])
        if T[:, 0].max() < .29 and T[:, 1].max() < .47: corners.append((P, T))
    q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f); print(name, len(corners), 'grass faces', [c[0].round().astype(int).tolist() for c in corners][:3])
    carved(content, q, B, 5., 6, 7., ornament, .3, PLACE, .9, .6); grass(q, B, corners, np.random.default_rng(int(name[-2:]))); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object23', 'Object24'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
