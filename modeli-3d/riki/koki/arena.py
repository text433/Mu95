"""arena.py <Content> <out Content> [ObjectNN ...]: the walls, stairs, gates and pillars of the Arena (au_04, au_10, au_09).

The stones, the two warriors with their swords and the shield with the sign were only painted.  Now every stone stands out by its own amount along the
joints of the picture (STONES: from u, from v, to u, to v in 1/500), and the frieze and the sign are cut as deep as their picture is light and dark.
Sizes, places and pictures stay.
"""
import os, sys
import numpy as np
from shapely.geometry import box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import apali, bmd, detail, jumts, muri
from devmajas import prism, soften, tiles
from ozols import find
from pilsmuri import carved
PLACE = os.path.join('map', '06-Arena', 'objects')
STONES = [(1, 1, 159, 37), (164, 1, 293, 37), (298, 1, 499, 37), (1, 43, 57, 133), (62, 43, 189, 192), (195, 43, 325, 132), (330, 43, 451, 132), (456, 43, 499, 132), (1, 139, 41, 256), (47, 197, 89, 287), (195, 138, 325, 192), (330, 138, 455, 285),
          (460, 138, 499, 256), (94, 197, 325, 287), (1, 262, 41, 286), (460, 262, 499, 285), (1, 291, 134, 346), (139, 292, 223, 336), (229, 292, 353, 336), (358, 288, 499, 345), (1, 351, 56, 401), (61, 351, 188, 400), (193, 342, 326, 400),
          (331, 350, 438, 496), (443, 350, 499, 401), (1, 406, 88, 498), (94, 405, 326, 493), (443, 406, 499, 498)]
v, u = np.mgrid[:128, :128] / 128 + .5 / 128
ramp = lambda a, b, x: np.clip((x - a) / (b - a), 0, 1)


def frieze(im, wide):
    """The warriors in their sunk panel, and the mouldings above and under it."""
    L = im @ (.299, .587, .114); inside = ramp(.088, .105, u) * ramp(.088, .105, 1 - u) * ramp(.372, .392, v) * ramp(.198, .214, 1 - v); figures = np.clip(.42 + .5 * (wide(L, 1.1) - wide(L, 9.)) / 24 + .35 * (wide(L, 3.) - wide(L, 14.)) / 16, 0, 1.15)
    row = np.repeat(L[:, 8:120].mean(1)[:, None], 128, 1); bands = np.clip(.62 + (wide(row, 1.2) - wide(row, 7.)) / 34, .2, 1); return inside * figures + (1 - inside) * bands


def sign(im, wide): L = im @ (.299, .587, .114); return .5 + (np.clip(.5 + .5 * (wide(L, 1.) - wide(L, 7.)) / 17 + .3 * (wide(L, 4.) - wide(L, 20.)) / 14, 0, 1) - .5) * ramp(0, .09, u) * ramp(0, .09, 1 - u)


CARVED = {'au_10': (9., 6, 15., frieze, 1.3), 'au_09': (8., 6, 12., sign, 1.0)}


def make(content, name, high=(3.0, 8.0), less=2.2):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); fine = apali.make(content, name, False, '06-Arena') if name in apali.ROUND['06-Arena'].split() else None
    if not fine: fine = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(fine)
    B = [np.array(b) for b in detail.pose(m)]; n = 0
    for q, x in zip(m.meshes, fine.meshes): q.v, q.n, q.t, q.f = [list(a) for a in ((q.v, q.n, q.t, q.f) if q.file.lower()[:5] in ('au_04', *CARVED) else (x.v, x.n, x.t, x.f))]      # the rest is as released
    for g in jumts.groups(m, B, 'au_04.j'):
        if min(muri.wide(g)) < 12: continue
        r = jumts.Roof(g['q'], B); soften(g, B)
        for i, j in tiles(g):
            for k, (a, b, c, d) in enumerate(STONES): n += prism(r, g, box(i + a / 500, j + b / 500, i + c / 500, j + d / 500), np.random.default_rng((i + 50) * 7919 + (j + 50) * 104729 + k).uniform(*high), less, flat=.6)
    for q in m.meshes:
        how = CARVED.get(q.file.lower()[:5])
        if how and q.file.lower().endswith('jpg'): n += carved(content, q, B, how[0], how[1], how[2], how[3], .4, PLACE, .9, how[4])
    print(name, n); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object01', 'Object02', 'Object03', 'Object04', 'Object05', 'Object06', 'Object07', 'Object08', 'Object12', 'Object21', 'Object22', 'Object27', 'Object39'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
