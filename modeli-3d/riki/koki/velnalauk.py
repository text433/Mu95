"""velnalauk.py <Content> <out Content> [ObjectNN ...]: the ruined walls of Devil Square (bacc00: Object01, Object02).

The big stones were only painted.  Now every stone stands out of the wall by its own amount, with the cut corners that its picture has (STONES: from u,
from v, to u, to v in 1/256 of the picture).  Sizes, places and the picture stay.
"""
import os, sys
import numpy as np
from shapely.affinity import translate
from shapely.geometry import Polygon
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, muri
from devmajas import prism, soften, tiles
from ozols import find
PLACE = os.path.join('map', '09-DevilSquare', 'objects')
STONES = [(.5, 1, 128, 57.5), (135, 1, 250.5, 57.5), (71, 65, 195, 121), (201, 65, 320, 121), (.5, 128.5, 127, 187.5), (133.5, 128.5, 250, 187.5), (70, 195, 198.5, 251), (205.5, 195, 319, 251)]


def stone(u0, v0, u1, v1, cut=3.2): return Polygon([(u / 256, v / 256) for u, v in ((u0 + cut, v0), (u1 - cut, v0), (u1, v0 + cut), (u1, v1 - cut), (u1 - cut, v1), (u0 + cut, v1), (u0, v1 - cut), (u0, v0 + cut))])


def make(content, name, high=(3.0, 8.0), less=2.4):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; n = 0
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    for number, g in enumerate(jumts.groups(m, B, 'bacc00')):
        if min(muri.wide(g)) < 24: continue
        r = jumts.Roof(g['q'], B); soften(g, B)
        for i, j in tiles(g):
            for k, s in enumerate(STONES):
                for shift in (0, -1) if s[2] > 256 and i == int(np.floor(g['shape'].bounds[0])) else (0,):
                    h = np.random.default_rng((i + shift + 50) * 7919 + (j + 50) * 104729 + k + number * 31).uniform(*high); n += prism(r, g, translate(stone(*s), i + shift, j), h, less, flat=.6)
    print(name, n); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object01', 'Object02'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
