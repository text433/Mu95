"""bluki.py <Content> <out Content> [ObjectNN ...]: the loose stone blocks and the stairs of Lost Tower (re_08: Object10, Object22, Object23).

They were boxes with sharp edges.  Now their edges are worn away unevenly and their faces are rough where the picture is light and dark.
Sizes, places and the picture stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from kugis import weld
from ozols import find
from pilsmuri import carved
PLACE = os.path.join('map', '04-LostTower', 'objects')
BLOCKS = {'Object22': (1.2, 3, 9., 2.2), 'Object23': (1.2, 3, 9., 2.2), 'Object10': (1.8, 5, 11., 2.4)}


def rough(im, wide): L = im @ (.299, .587, .114); return np.clip(.5 + .5 * (wide(L, 2.2) - wide(L, 14.)) / 9, 0, 1)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or BLOCKS:
        m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; deep, times, limit, worn = BLOCKS[name]
        for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f); carved(content, q, B, deep, times, limit, rough, worn, PLACE, .3); weld(q)
        bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
