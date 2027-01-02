"""argamuri.py <Content> <out Content>: the outer walls of Lorencia (StoneMuWall02, StoneMuWall03, StoneMuWall04).

The wall was a few flat sides with a picture.  Now every stone stands out by its own amount with a worn edge and a joint, the carved frieze under
it is a band of its own, and the two moss green masks are domed and cut as deep as their picture is light and dark.  Sizes and pictures stay.
"""
import os, sys
import numpy as np
from shapely.geometry import box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, muri
from devmajas import prism, soften, tiles
from ozols import MAP, find
from pilsmuri import carved
v, u = np.mgrid[:128, :128] / 128 + .5 / 128
DOME = np.sqrt(np.clip(1 - ((u - .5) / .46) ** 2 - ((v - .46) / .5) ** 2, 0, 1))


def mask(im, wide):
    light = im.mean(2); return DOME * .62 + np.clip(DOME * 3, 0, 1) * np.clip(wide(light - wide(light, 9), 1.2) / 38, -1, 1) * .38


def make(content, name):
    m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; tell = {}
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    for g in jumts.groups(m, B, 'c_wall04'):
        if min(muri.wide(g)) < 12: continue
        r = jumts.Roof(g['q'], B); soften(g, B)
        for i, j in tiles(g):
            rg = np.random.default_rng((i + 50) * 7919 + (j + 50) * 104729); a, b = box(i + .004, j + .003, i + .996, j + .862), box(i, j + .868, i + 1, j + .997); tell['stone'] = tell.get('stone', 0) + prism(r, g, a, rg.uniform(3.2, 5.4), 1.8, flat=.6) + prism(r, g, b, 1.7, .8, flat=.6)
    for q in m.meshes:
        if q.file.lower()[:8] in ('c_wall05', 'c_wall06'): tell[q.file] = carved(content, q, B, 15., 6, 14., mask, place=MAP)
    print(name, tell); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('StoneMuWall02', 'StoneMuWall03', 'StoneMuWall04'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
