"""drupas.py <Content> <out Content>: the rubble on the floor of the Dungeon (Object05) as broken stones.

Six small lumps of eight or so triangles each.  Every one is broken by the tool for boulders (akmeni.py) on its own, then they are put together again
in their old places, with their old picture.
"""
import copy, os, sys, tempfile
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import akmeni, bmd, detail, shutil
import numpy as np
from apali import pieces
from laudis import sub
from ozols import find
from smede import add
PLACE, NAME = os.path.join('map', '01-Dungeon', 'objects'), 'Object05'

if __name__ == '__main__':
    content, out = sys.argv[1:3]; m = bmd.load(find(os.path.join(content, PLACE), NAME + '.bmd')); q, = m.meshes; B = np.array(detail.pose(m)); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); all_ = []
    with tempfile.TemporaryDirectory() as t:
        d = os.path.join(t, PLACE); os.makedirs(d); shutil.copy(find(os.path.join(content, PLACE), q.file.rsplit('.', 1)[0] + '.OZJ'), d)
        for k, faces in enumerate(pieces(q, P)): one = copy.copy(m); one.meshes = [sub(q, faces)]; bmd.save(one, os.path.join(d, f'Object{k + 10}.bmd')); all_.append(akmeni.make(t, PLACE, f'Object{k + 10}', 2, 13, (.76, .95), 1.5).meshes[0])
    first = all_[0]; [add(first, o) for o in all_[1:]]; m.meshes = [first]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, NAME + '.bmd')); print(NAME, [(x.file, len(x.v), len(x.f), x.tex) for x in m.meshes])
