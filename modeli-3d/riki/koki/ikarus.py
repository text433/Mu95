"""ikarus.py <Content> <out Content> [ObjectNN ...]: the ruins above the clouds of Icarus (top02_R): the arches (Object11), the castle with four towers (Object13), the
broken bridge (Object15).

The stone was only painted on flat walls.  Now it is worn: lumps, ledges and broken edges come from the game's own picture.  The pictures are added to what lies behind them, so
nothing is put in front of anything: points move, no part is new.  By the winged figures on the arch and at thin spires nothing moves.
Afterwards: vieglak.py, arpuse.py.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from muskuli import swell
from ozols import find
from tuksnesis import relief
from zobeni import thick
PLACE = os.path.join('map', '10-Icarus', 'objects')
# how deep, the longest edge, blur of the relief, blur of the surroundings (of 256), grey steps for full height, from which to which thickness it grows
RUINS = {'Object11': (4.5, 24., 2.8, 14., 16., (6., 16.)), 'Object13': (9., 40., 2.8, 14., 16., (16., 60.)), 'Object15': (4., 22., 2.6, 14., 14., (3., 9.))}


def make(content, name):
    deep, limit, fine, broad, gain, thin = RUINS[name]; m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]; rg = np.random.default_rng(1)
    X = {k: np.array([[B[q.v[i][0]][:3] @ [*q.v[i][2:5], 1] for i in f[0][:3]] for f in q.f]) for k, q in enumerate(m.meshes)}
    for k, q in enumerate(m.meshes):
        if not q.file.lower().startswith('top02'): continue
        solid = thick(X[k], *thin); S = [np.einsum('ij,njk->nik', rg.dirichlet((1, 1, 1), 300), x).reshape(-1, 3) for j, x in X.items() if j != k]; S = np.concatenate(S) if S else None
        where = solid if S is None else (lambda P: solid(P) * np.array([np.clip((np.sqrt(((S - p) ** 2).sum(1).min()) - 4.) / 12., 0, 1) for p in P]))
        swell(q, B, relief(mufiles.read(find(os.path.join(content, PLACE), q.file.rsplit('.', 1)[0] + '.OZJ')), fine, broad, gain), {None: deep}, limit, 4, (), .3, tile=True, where=where)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or RUINS: m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes], flush=True)
