"""tuksnesis.py <Content> <out Content> [ObjectNN ...]: the two rocks on the sea floor of Atlans (SEA), the snake
at the door of the Dungeon and the statues of Lorencia (SNAKE), and the stone and the wood of Tarkan that was only painted (THINGS): the heads of the giants, the broken
pillars, the rock arches, the pinnacles, the boulders, and the stumps.

Each one becomes round first and then gets the relief of its own picture: what is light stands out, the dark joints and cracks go in.
Sizes, places and pictures stay, so the colours are the same.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from apali import pieces
from karogs import blur
from kugis import weld
from laudis import space, sub
from muskuli import swell
from ozols import find
from smede import add
PLACE = os.path.join('map', '08-Tarkan', 'objects')
HEAD = {'face2': (5.5, 16., 4, 2.2, 14., 24., .3), 'face': (4.2, 13., 4, 1.8, 12., 26., .3)}; ARCH = {'ston': (13., 26., 4, 2.6, 18., 22., .3)}
# picture: how deep, the longest edge, how often cut, blur of the relief, blur of the surroundings (of 256), grey steps for full height, how soft an edge has to be to stay round
THINGS = {'Object10': {'col2': (2.8, 12., 4, 3.4, 16., 20., .3)}, 'Object11': {'col': (4.2, 11., 4, 2., 13., 20., .3)}, 'Object15': HEAD, 'Object55': HEAD, 'Object45': ARCH, 'Object46': ARCH, 'Object48': ARCH, 'Object37': {'test18': (6., 13., 4, 2., 12., 24., .3)},
          'Object52': {'ston2': (6., 11., 3, 2.4, 16., 22., .3)}, 'Object29': {'test17': (3.4, 15., 4, 5., 22., 16., .3)}, 'Object57': {'test37': (3., 7., 3, 2.4, 14., 20., .3)}}
# the same for the sea floor of Atlans
SEA = {'Object21': {'ston00': (13., 22., 4, 1.8, 12., 18., .3)}, 'Object01': {'sea01': (7., 13., 4, 2., 13., 16., .3)}}
SNAKE = {'DoungeonGate01': {'copra_gate': (3.6, 11., 4, 1.6, 9., 22., .3, 150.)},   # the last one: smaller parts stay smooth
         'StoneStatue01': {'stone_statue02': (3.4, 8., 4, 2., 11., 22., .3)}, 'StoneStatue02': {'stone_statue01': (4.5, 15., 4, 2., 11., 22., .3)}, 'StoneStatue03': {'angel_stone_statue': (2.4, 7., 4, 2., 11., 22., .3)}}


def relief(im, fine, broad, gain):
    """-1..1 over a picture that repeats."""
    L = np.asarray(im.convert('L').resize((256, 256)), float); g = lambda r: (lambda x: np.exp(-(x / r) ** 2 / 2) / np.exp(-(x / r) ** 2 / 2).sum())(np.arange(-int(3 * r), int(3 * r) + 1)); wide = lambda r: blur(np.pad(L, 80, mode='wrap'), g(r))[80:-80, 80:-80]
    return np.tanh((wide(fine) - wide(broad)) / gain)


def make(content, name, place=PLACE, things=THINGS):
    m = bmd.load(find(os.path.join(content, place), name + '.bmd')); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]
    for q in m.meshes:
        k = q.file.lower().rsplit('.', 1)[0]
        if k in things[name]:
            deep, limit, times, fine, broad, gain, sharp, *least = things[name][k]; calm = []
            if least: P = space(q, B); G = [(np.ptp(P[sorted({i for f in g for i in f[0]})], axis=0).max() > least[0], g) for g in pieces(q, P)]; rest, part = (sub(q, [f for big, g in G if big == w for f in g]) for w in (False, True)); q.v, q.n, q.t, q.f = part.v, part.n, part.t, part.f; calm = [rest]
            where = None
            if calm and len(calm[0].f):                    # by the smaller parts nothing moves, so no slits open there
                R = space(calm[0], B); mix = np.random.default_rng(1).dirichlet((1, 1, 1), 60); S = np.concatenate([mix @ R[list(f[0][:3])] for f in calm[0].f]); where = lambda X: np.clip(np.array([np.sqrt(((S - x) ** 2).sum(1).min()) for x in X]) / 14. - .12, 0, 1)
            swell(q, B, relief(mufiles.read(find(os.path.join(content, place), k + '.OZJ')), fine, broad, gain), {None: deep}, limit, times, (), sharp, tile=True, where=where); [add(q, o) for o in calm]; weld(q)
    print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes]); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for place, things in ((PLACE, THINGS), (PLACE.replace('08-Tarkan', '07-Atlans'), SEA), (PLACE.replace('08-Tarkan', '00-Lorencia'), SNAKE)):
        folder = os.path.join(out, place); os.makedirs(folder, exist_ok=True)
        for name in things:
            if not sys.argv[3:] or name in sys.argv[3:]: bmd.save(make(content, name, place, things), os.path.join(folder, name + '.bmd'))
