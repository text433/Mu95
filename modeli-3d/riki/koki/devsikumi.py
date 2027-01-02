"""devsikumi.py <Content> <out Content>: the signposts of Devias (Object59, Object60) and its flags on spears (Object84, Object85, Object86).

The signs were flat boxes: now each is three boards with worn edges, nails and a ridge of snow on top, on a round post that bends as before and
stands in a small heap of snow.  The cloth of the flags bends in one wave (see karogs.py), the spears are round with a ridged blade and a collar.
No new pictures.
"""
import os, sys
import numpy as np
from shapely.geometry import Polygon, box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts
from ozols import find
from celms import Skin
from karogs import cloth, poses
from devmajas import prism, rivet, PLACE
unit = detail.unit


SIGNS = {       # left end of the board on the picture, points from left to right; the boards; the picture of the snow; the bent post (height, x, y)
    'Object59': (-43.71, 39.96, .03, .85, .48, .10, [(.03, .50), (.18, .29), (.03, .03), (.86, .03), (.995, .29), (.85, .50)], ((.03, .185), (.187, .335), (.337, .50)), .005, [(0, -1.1, .1), (61, -5.1, .1), (118.7, 4.3, 1.9), (168.3, -1.1, .1)]),
    'Object60': (-38.18, 45.49, .15, .97, .99, .59, [(.15, .995), (.005, .79), (.15, .53), (.97, .53), (.82, .79), (.97, .995)], ((.53, .685), (.687, .835), (.837, .995)), .505, [(0, -1.46, .1), (52.9, -.17, .1), (148.5, -3.2, 5.6), (168.3, -1.46, .1)])}


def sign(content, name):
    left, right, u0, u1, low, high, shape, boards, white, bent = SIGNS[name]
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; rg = np.random.default_rng(int(name[-2:])); board, post = m.meshes; s = Skin(board, B[0]); r = jumts.Roof(board, B)
    M = np.array([[(right - left) / (u1 - u0), 0, 0], [0, 0, (114.1 - 142.5) / (low - high)], [0, 0, 0.]]); M[2] = np.array([right, 0, 114.1]) - u1 * M[0] - low * M[1]; shape = Polygon(shape)
    for y, n in ((-9.25, -1.), (-9.25, 1.)):
        g = dict(q=board, M=M + np.array([[0, 0, 0], [0, 0, 0], [0, y, 0]]), n=np.array([0, n, 0]), bone=0, shape=box(-1, -1, 2, 2), faces=[])
        for a, b in boards: prism(r, g, box(0, a, 1, b).intersection(shape), 4.1 * rg.uniform(.9, 1.1), .9)
        for u in (-3.5, 3.5):
            for a, b in boards: rivet(r, g, (bent[2][1] * .3 + u - M[2][0]) / M[0][0], min(max((a + b) / 2, high + .01), low - .05), 3.8, 1.3, 1.0)
    X = np.linspace(left + .7, right - .7, 15); H = 5.5 * np.sin(np.pi * np.clip(np.linspace(.04, .96, 15), 0, 1)) ** .45 * rg.uniform(.75, 1.2, 15); A = np.linspace(-.25, np.pi + .25, 9)      # snow lies along the top
    s.grid([[np.array([x, -9.25 + np.cos(a) * (5.6 if 0 < i < 14 else 1.5), 146.6 + max(np.sin(a), -.2) * h]) for a in A] for i, (x, h) in enumerate(zip(X, H))], [[(.25 + .5 * (i / 14), white + .05 * (k / 8)) for k in range(9)] for i in range(15)], lambda i, j, p: p - np.array([p[0], -9.25, 144]))
    k = Skin(post, B[0]); bent = np.array(bent); Z, C = bent[:, 0], bent[:, 1:]; U = np.array([1., .7, .16, .05]); z = np.linspace(0, 168.3, 15); T = np.linspace(0, 2 * np.pi, 11); along = lambda q: np.array([np.interp(q, Z, C[:, 0]), np.interp(q, Z, C[:, 1])])
    line = np.array([(along(max(q - 9, 0)) + along(q) + along(min(q + 9, 168.3))) / 3 for q in z]); R = np.interp(z, [0, 40, 168], [8.4, 7.4, 6.4]) * rg.uniform(.96, 1.05, 15); ridge = 1 + .05 * np.sin(T * 5)
    k.grid([[np.array([c[0] + np.cos(t) * q * e, c[1] + np.sin(t) * q * e, h]) for t, e in zip(T, ridge)] for c, q, h in zip(line, R, z)], [[(np.interp(h, Z, U), .77 + .18 * abs(1 - j / 5)) for j in range(11)] for h in z], lambda i, j, p: p - np.array([*line[i], p[2]]))
    top = [(168.0, 7.2, .03), (171.5, 7.6, .02), (175.5, 5.6, .01), (177.6, 2.4, .005), (178, .1, .002)]; k.grid([[np.array([line[-1][0] + np.cos(t) * q, line[-1][1] + np.sin(t) * q, h]) for t in T] for h, q, _ in top], [[(u, .86 + .07 * np.cos(t)) for t in T] for _, _, u in top], lambda i, j, p: p - np.array([*line[-1], 168.]))
    heap = [(-1, 21), (2.2, 19), (5.2, 14.5), (7.4, 10), (8.2, 7)]; wob = 1 + .14 * np.sin(T * 2 + 1) + .07 * np.sin(T * 3); wob[-1] = wob[0]; k.grid([[np.array([C[0][0] + np.cos(t) * q * e, .1 + np.sin(t) * q * e, h]) for t, e in zip(T, wob)] for h, q in heap], [[(.965 + .03 * i / 4, .80 + .05 * np.cos(t)) for t in T] for i in range(5)], lambda i, j, p: p - np.array([-1.1, .1, -14.]))
    return m


def flag(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); q = m.meshes[1]; B = poses(m, 0); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); z = P[:, 2]; c = P[:, :2].mean(0); tip, wide, neck = z.max(), P[3][2], P[5][2]; low, foot = P[9][2], z.min(); bone = q.v[0][0]
    cloth(m, 'badge_0'); s = Skin(q, B[bone], bone); T = np.linspace(0, 2 * np.pi, 11); ring = lambda rows, us, shape=lambda t: 1.: s.grid([[np.array([c[0] + np.cos(t) * r * shape(t), c[1] + np.sin(t) * r * shape(t), h]) for t in T_] for h, r in rows], [[(u, .575 - .15 * np.sin(t)) for t in T_] for u in us], lambda i, j, p: p - np.array([*c, p[2]]))
    T_ = T; Z = np.linspace(low, neck, 6); ring([(h, 2.35) for h in Z], np.linspace(.67, .93, 6)); ring([(low + 1, 2.3), (low - 3, 3.4), (foot + (low - foot) * .25, 4.6), (foot, 5.2)], (.67, .72, .8, .66))
    for h in (neck - 2, neck - 34): ring([(h - 3, 2.3), (h - 2.2, 3.5), (h, 4.0), (h + 2.2, 3.5), (h + 3, 2.3)], (.93, .9, .86, .9, .93))
    T_ = np.linspace(0, 2 * np.pi, 17); f = np.array([0, .12, .3, .45, .6, .8, .93, 1.]); h = neck + (tip - neck) * f; w = np.array([2.6, 3.2, 5.4, 6.1, 5.0, 2.8, 1.1, .1]); ring(list(zip(h, w)), np.interp(f, [0, .31, 1], [.94, .64, .03]), lambda t: .46 + .54 * abs(np.cos(2 * t)) ** 2.2)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in ('Object59', 'Object60', 'Object84', 'Object85', 'Object86'):
        m = sign(content, name) if name in SIGNS else flag(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, len(m.bones), [(q.file, len(q.v), len(q.f)) for q in m.meshes])
