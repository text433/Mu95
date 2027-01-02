"""tornis.py <Content> <out Content>: the walls, gates and pillars of the Lost Tower (Object02, Object04 to Object09, Object19 to Object21).

The plates of these walls, their hoops, the black wedges and the signs were only painted on flat stone.  Now each of them stands out of the wall or goes
into it as deep as the picture shows: the seams and the wedges are cut in, the frames round them and the carving stand out, and the plates are a little
round.  The folds of the green hangings are soft waves.  Sizes, places and pictures stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import find
from pilsmuri import carved
PLACE = os.path.join('map', '04-LostTower', 'objects')


def stone(a, wide):
    """What is darker than the stone round it goes in, what is lighter comes out; broad forms more than fine ones."""
    L = a @ (.299, .587, .114); m = wide(L, 1.5); far = wide(L, 11.); return .9 * np.clip((m - far) / 34, -1.1, .9) + .5 * np.clip((wide(L, 3.5) - far) / 20, -1, 1)


def cloth(a, wide):
    L = a @ (.299, .587, .114); m = wide(L, 1.6); return np.clip((m - wide(L, 9.)) / 30, -1, 1)


def scroll(a, wide):
    L = a @ (.299, .587, .114); s = (wide(L, 1.2) - wide(L, 8.)) / 20; return .5 + .5 * np.clip(np.sign(s) * np.maximum(abs(s) - .35, 0), -1, 1)      # the plain stone stays plain


CARVED = {'re_04': (stone, 4.2, 13.), 're_05': (stone, 3.6, 8.), 're_07': (cloth, 2.4, 9.)}
FINE = {'re_07': (scroll, 3.4, 7., .5), 're_04': (stone, 3.4, 7., .7), 't17': (scroll, 3.6, 4., .45), 't18': (scroll, 3.6, 5., .45), 't19': (scroll, 2.6, 2.5, .4)}      # pedestals and the barrel (SMALL)
WIDE = {'Object19': (1.3, 1), 'Object20': (.9, 2.2), 'Object21': (.9, 2.2)}      # the wall with the door and the floating rings: how much deeper the carving is, and how much longer the edges
SMALL = 'Object14', 'Object20', 'Object21', 'Object24', 'Object25', 'Object26'


def make(content, name, times=None):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]
    if name in SMALL: fine = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(fine)
    for k, q in enumerate(m.meshes):
        if name in SMALL:
            how = FINE.get(q.file.lower().rsplit('.', 1)[0])
            if how and len({v[0] for v in q.v}) == 1: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f); d, e = WIDE.get(name, (1, 1)); carved(content, q, B, how[1] * d, 6, how[2] * e, how[0], .2, PLACE, .9, how[3] * d)
            else: x = fine.meshes[k]; q.v, q.n, q.t, q.f = x.v, x.n, x.t, x.f
            continue
        how = CARVED.get(q.file.lower().rsplit('.', 1)[0])
        if how: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f); carved(content, q, B, how[1] * WIDE.get(name, (1,))[0], 7, how[2], how[0], .4, PLACE, .9)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object02', 'Object04', 'Object05', 'Object06', 'Object07', 'Object08', 'Object09', 'Object19', *SMALL): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
