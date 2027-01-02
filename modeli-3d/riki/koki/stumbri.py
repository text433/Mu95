"""stumbri.py <Content> <out Content>: the hollow trunk of Noria (Object31).

The bark was a flat picture on a few big plates.  Now its ridges stand out and its cracks go in where the picture shows them, and the outline is
uneven like a real old tree.  Every point keeps its place in the game's own pictures,
so the colours do not change.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import find
from pilsmuri import carved
PLACE = os.path.join('map', '03-Noria', 'objects')


def ridges(c, wide):
    """Light ridges over dark cracks, and the broad swell of the trunk below them."""
    L = c.mean(2); near, far = wide(L, .9), wide(L, 9.); return np.clip(.5 + (near - far) / 70, 0, 1) * .55 + np.clip(.5 + (wide(L, 3.) - far) / 50, 0, 1) * .45


HOW = {'Object31': {'wood002': (19., 6, 17., 0)}}


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]
    for q in m.meshes:
        how = HOW[name].get(q.file.lower().rsplit('.', 1)[0])
        if how: carved(content, q, B, how[0], how[1], how[2], ridges, 0, PLACE, how[3])
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or HOW:
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
