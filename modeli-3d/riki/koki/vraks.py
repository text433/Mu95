"""vraks.py <Content> <out Content>: the shipwreck of Atlans (Object13 hull).

The hull had its boards painted on; now every board has its own thickness and worn edges.  Sizes, places and pictures stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from kugis import HULL, boards, weld
from ozols import find
PLACE = os.path.join('map', '07-Atlans', 'objects')


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in ('Object13',):
        m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]
        for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
        print('boards', [boards(m, B, f, HULL, (2.0, 4.6), 1.5, 6) for f in ('wooda.jpg', 'wood02.jpg')])
        [weld(q) for q in m.meshes]; bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
