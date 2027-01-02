"""pagrabi.py <Content> <out Content>: the walls, columns, gates and tables of the Dungeon (NAMES).

The stones, the frieze and the mask were painted on flat sides.  Now every stone stands out by its own amount between the joints that the picture has,
the frieze is a band of its own, and the mask in the niche is cut as deep as its picture is light and dark.  Sizes, places and pictures stay.
"""
import os, sys
import numpy as np
from shapely.affinity import translate
from shapely.geometry import box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, kauli, muri
from devmajas import prism, soften, tiles
from ozols import find
from pilsmuri import carved
PLACE = os.path.join('map', '01-Dungeon', 'objects')
NAMES = ('Object01', 'Object04', 'Object06', 'Object07', 'Object13', 'Object51', 'Object03', 'Object08', 'Object14', 'Object16', 'Object17', 'Object19', 'Object20', 'Object15', 'Object40', 'Object31', 'Object56', 'Object26', 'Object27', 'Object34', 'Object57', 'Object58', 'Object59', 'Object60', 'Object21', 'Object22')
# the pieces of every picture: from u, from v, to u, to v, how far it stands out (from, to)
PARTS = {'deep_wall01': [(.232, .004, .765, .826, 2.2, 4.4), (.778, .004, 1.222, .826, 2.2, 4.4), (.002, .846, .998, .882, 3.6, 3.6), (0, .890, 1, .998, 1.6, 1.6)],
         'deep_wall04': [(.232, .176, .765, .98, 2.2, 4.0), (.778, .176, 1.222, .98, 2.2, 4.0), (.002, .006, .998, .048, 3.4, 3.4), (0, .056, 1, .165, 1.6, 1.6)],
         'deep_wall12': [(.196, .106, .580, .549, 3.4, 6.4), (.591, .106, .996, .375, 3.4, 6.4), (.591, .387, .996, .549, 3.4, 6.4), (.004, .202, .184, .549, 3.4, 6.4), (.004, .004, .184, .190, 3.4, 6.4), (.196, .004, .484, .094, 3.4, 6.4),
                         (.496, .004, .888, .094, 3.4, 6.4), (.900, .004, .996, .094, 3.4, 6.4), (.290, .566, .996, .829, 3.4, 6.4), (.004, .566, .278, .996, 3.4, 6.4), (.290, .842, .996, .996, 3.4, 6.4)]}

# the coffins: four boards, the iron below them and the strips of the rim
BOARDS = {'wood01': [(.05, .588, .52, .658, 1.3, 2.2), (.05, .665, .52, .731, 1.3, 2.2), (.05, .738, .52, .806, 1.3, 2.2), (.05, .813, .52, .876, 1.3, 2.2), (.05, .886, .52, .93, 2.4, 2.4), (.50, .012, .97, .072, 1.2, 1.2)]}


def mask(im, wide): light = im.mean(2); return .35 + .65 * np.clip(wide(light - wide(light, 12), 1.1) / 52, -1, 1)


def plate(im, wide):
    """The iron bracket and the knob on the slab: what differs from the plain stone, and its own light."""
    L = im.mean(2); h = np.clip(.28 + .42 * np.clip((wide(L, 1.2) - wide(L, 7.)) / 17, -1, 1) + .42 * np.clip((wide(L, 4.) - wide(L, 16.)) / 11, -1, 1), 0, 1); v = np.mgrid[:128, :128][0] / 128; low = np.clip((v - .40) / .05, 0, 1) * np.clip((1. - v) / .03, 0, 1); return .3 + (h - .3) * (.25 + .75 * low)


def head(im, wide): L = im.mean(2); return np.clip(.45 + .5 * np.clip((wide(L, 1.1) - wide(L, 7.)) / 24, -1, 1), 0, 1)


# the picture, how deep, how long an edge may stay, the height from the picture, and how straight an edge must be to stay whole
RELIEF = {'deep_wall02': (5.5, 7., mask, 0), 'deep_wall10': (7., 9., plate, .8), 'deep_dragon': (5., 9., head, 1.3)}


# smaller things take less: the same for one model only
OWN = {'Object31': {'deep_wall10': (2.6, 6., plate, .5)}, 'Object56': {'deep_wall10': (2.2, 6., plate, .5), 'deep_wall09': (1.6, 5., head, .4)}, **{n: {'deep_wall09': (2.4, 4., head, .35), 'deep_wall07': (1.5, 7., head, .5)} for n in ('Object26', 'Object27', 'Object34')},
       **{n: {'deep_wall07': (3., 7., head, .5)} for n in ('Object57', 'Object58', 'Object59', 'Object60')}}


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; tell = {}; fine = kauli.make(content, os.path.join(PLACE, name)) if name == 'Object19' else None                                                             # the skeleton on the table
    if not fine: fine = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(fine)
    for q, x in zip(m.meshes, fine.meshes): q.v, q.n, q.t, q.f = [list(a) for a in ((q.v, q.n, q.t, q.f) if q.file.lower().startswith('deep') or name in ('Object21', 'Object22') else (x.v, x.n, x.t, x.f))]
    for file, parts in (BOARDS if name in ('Object21', 'Object22') else PARTS).items():
        for g in jumts.groups(m, B, file):
            if min(muri.wide(g)) < 9: continue
            r = jumts.Roof(g['q'], B); soften(g, B)
            for i, j in tiles(g):
                for k, (u0, v0, u1, v1, a, b) in enumerate(parts): h = np.random.default_rng((i + 50) * 7919 + (j + 50) * 104729 + k).uniform(a, b); tell[file] = tell.get(file, 0) + prism(r, g, box(i + u0, j + v0, i + u1, j + v1), h, min(1.6, h * .7), flat=.6)
    for q in m.meshes:
        k = q.file.lower().rsplit('.', 1)[0]; how = OWN[name].get(k) if name in OWN else RELIEF.get(k)
        if how: tell[q.file] = carved(content, q, B, how[0], 6, how[1], how[2], place=PLACE, firm=.9 * (how[3] > 0), lazy=how[3])
    print(name, tell); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or NAMES: m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
