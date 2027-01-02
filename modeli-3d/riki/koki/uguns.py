"""uguns.py <Content> <out Content>: the torch on a stand and the torch on a wall of Lorencia (FireLight01, FireLight02) and the torch
on the walls of the Dungeon (Object42).

The basket for the fire was a picture with holes on a flat sheet, and so were the feet.  Now it is forged: round bars with points, two hoops, a
turned cup and pole, feet that curl at the end, and a strap with rivets.  Size, place, the glowing coals and the colours of the pictures stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from ozols import MAP, find
from zimes import bar, smooth
unit = detail.unit


def hoop(s, c, d, r, thick, parts=18, sides=5):
    x = unit(np.cross(d, (.2, .9, .1))); y = np.cross(d, x); a = np.arange(parts + 1) / parts * 2 * np.pi; b = np.arange(sides + 1) / sides * 2 * np.pi; out = [x * np.cos(t) + y * np.sin(t) for t in a]; N = np.array([[o * np.cos(t) + d * np.sin(t) for t in b] for o in out])
    s.grid(np.array([c + o * r for o in out])[:, None] + N * thick, [[s.look(q) for q in row] for row in N], lambda i, j, p: N[i, j])


def basket(s, c, d, low, high, r0, r1, count, thick, turn=0.):
    """Bars from the ring `low` to the ring `high` along d, every one with a point, and two hoops outside them."""
    x = unit(np.cross(d, (.2, .9, .1))); y = np.cross(d, x); r = lambda t: r0 + (r1 - r0) * t ** .75; at = lambda t: low + (high - low) * t
    for k in range(count):
        o = x * np.cos(turn + k / count * 2 * np.pi) + y * np.sin(turn + k / count * 2 * np.pi); t = (-.06, .3, .62, .78, .80, .88, 1.)
        bar(s, [c + d * at(u) + o * r(max(u, 0)) for u in t], [thick, thick, thick, thick, thick * 1.75, thick * 1.5, .01], 5)
    for t in (.12, .58): hoop(s, c + d * at(t), d, r(t) + thick * .7, thick * .95)


def lathe(s, c, d, shape, sides=12):
    """shape: how far along d, and how wide."""
    x = unit(np.cross(d, (.2, .9, .1))); y = np.cross(d, x); a = np.arange(sides + 1) / sides * 2 * np.pi; h, r = np.array(shape, float).T; slope = np.gradient(r) / np.maximum(np.abs(np.gradient(h)), 1e-3); O = [x * np.cos(t) + y * np.sin(t) for t in a]
    s.grid([[c + d * z + o * w for o in O] for z, w in zip(h, r)], [[s.look(unit(o - d * np.clip(k, -2, 2) * .7), z) for o in O] for z, k in zip(h, slope)], lambda i, j, p: O[j] - d * np.clip(slope[i], -2, 2))


def stand(m, B):
    light, pole, _ = m.meshes; s = Skin(light, B); up = np.array([0, 0, 1.]); s.look = lambda q, z=0: (.16 + .7 * (.5 - .5 * q[2]) ** .8, .385); o = np.array([0, .05, 0])
    for a in np.arange(4) * np.pi / 2:                       # the feet
        w = np.array([np.cos(a), np.sin(a), 0]); bar(s, smooth([o + w * r + up * z for r, z in ((3.5, 27), (9.5, 26.5), (15, 20), (19.5, 9.5), (25, 2.2), (29.2, 2.4), (29.6, 6.2), (26.6, 7.0))], 15), np.r_[np.linspace(2.5, 1.9, 11), 1.7, 1.5, 1.4, 1.2], 6)
    hoop(s, o + up * 10, up, 18.3, 1.1, 20); basket(s, o, up, 152.4, 176.5, 18.2, 24.6, 12, .95)
    p = Skin(pole, B); p.look = lambda q, z=0: (.12 + .6 * (.5 - .5 * q[2]), .17 + .1 * abs((z / 45) % 2 - 1))
    lathe(p, o, up, [(-.4, .5), (-.2, 3.2), (2, 4.4), (6, 4.4), (8, 3.2), (17, 3.3), (19, 5.4), (23, 6.2), (27, 5.4), (29, 3.6), (33, 4.5), (36, 3.7), (70, 3.9), (73, 5.6), (77, 6.1), (81, 5.6), (84, 3.9), (118, 3.6), (120, 5.0), (123, 5.6), (126, 4.6), (129, 3.6), (132, 5.2), (137, 9.5), (143, 14.2), (148, 17.2), (150.5, 18.2), (151.5, 19.9), (154, 19.9), (155, 18.6), (154.6, 16.5)])


def wall(m, B):
    tile, sheet, _ = m.meshes; s = Skin(tile, B); s.look = lambda q, z=0: (.3 + .28 * abs((z / 30) % 2 - 1), .385 - .1 * (.5 + .5 * q[2])); foot, top = np.array([0, 0, 1.8]), np.array([0, -24.9, 55.3]); d = unit(top - foot); long = np.linalg.norm(top - foot)
    lathe(s, foot, d, [(-5.5, .05), (-4.6, 1.5), (-3, 2.2), (-1.2, 1.7), (0, 2.1), (long * .55, 4.4), (long * .57, 5.6), (long * .62, 5.9), (long * .66, 4.9), (long * .8, 6.1), (long * .93, 8.2), (long * .96, 9.6), (long, 9.8), (long + .8, 9.0), (long + .4, 7.4)])
    for side in (-1, 1):                                     # the strap that holds it, with its rivets
        line = smooth([(0, -18.6, 43.0), (side * 5.6, -16.8, 43.6), (side * 10.5, -9.5, 46.6), (side * 14.2, -1.6, 50.2), (side * 18.5, .1, 51.4)], 9); rows = [[p + np.array([0, 0, h]) + np.array([side * .2, -1, 0]) * k for h, k in ((-3.4, 0), (-3.4, 1.1), (3.4, 1.1), (3.4, 0), (-3.4, 0))] for p in line]
        s.grid(rows, [[(.3 + .04 * i, v) for v in (.4, .385, .285, .27, .4)] for i in range(9)], lambda i, j, p: p - line[i] - np.array([0, .5, 0]) * (-1) ** (j > 4))
        for i in (3, 7): lathe(s, line[i] + np.array([side * .2, -1, 0]) * 1.0, unit(np.array([side * .25, -1, 0])), [(0, 1.9), (.8, 1.6), (1.5, .05)], 7)
    b = Skin(sheet, B); b.look = lambda q, z=0: (.06, .55 + .3 * (.5 - .5 * q[2])); basket(b, top, d, -1., 21.5, 9.2, 11.8, 8, .8)


def torch(m, B):
    wood, fire = m.meshes; s = Skin(wood, B); foot, top = np.array([0, -8.2, 178.]), np.array([0, -28.0, 224.5]); d = unit(top - foot); long = np.linalg.norm(top - foot); s.look = lambda q, z=0: (.09 + .18 * (z / long), .655 - .05 * q[2])
    lathe(s, foot, d, [(-1.6, .05), (-1, 1.7), (1, 2.3), (3, 1.9), (long * .3, 2.5), (long * .55, 3.1), (long * .8, 4.1), (long * .92, 5.0), (long * .98, 5.3), (long + 1, 4.2)], 10); s.look = lambda q, z=0: (.905 + .012 * q[0], .86 - .07 * q[2])
    for t, r in ((.50, 3.4), (.62, 3.7), (.90, 5.4)): hoop(s, foot + d * long * t, d, r, .8, 14)
    c = foot + d * long * .56                               # the arm from the wall: two bent bars that hold a ring, each with its plate
    for e in (-1, 1): bar(s, smooth([c + [e * 3.6, 1.5, 0], [e * 9.5, c[1] + 2, 206.3], [e * 13.5, -9, 206.6], [e * 15.6, -2, 206.5], [e * 15.8, 2.2, 206.5]], 9), np.r_[np.linspace(1.7, 2.1, 8), 2.1], 7); lathe(s, np.array([e * 15.8, 2.6, 206.5]), np.array([0, -1., 0]), [(0, 4.3), (1.2, 4.2), (1.9, 3.2), (2.6, 2.2)], 10)
    f = Skin(fire, B); f.look = lambda q, z=0: (.5 + .3 * q[0], .48 - .28 * (q @ d)); lathe(f, foot, d, [(long - 4.5, 3.6), (long - 3, 5.6), (long - .5, 6.6), (long + 1.5, 6.0), (long + 2.6, 6.5), (long + 5, 5.8), (long + 6.5, 4.6), (long + 8.5, 2.6), (long + 9.6, .05)], 12)


DUNGEON = os.path.join('map', '01-Dungeon', 'objects')


def make(content, name): m = bmd.load(find(os.path.join(content, DUNGEON if name == 'Object42' else MAP), name + '.bmd')); {'FireLight01': stand, 'FireLight02': wall, 'Object42': torch}[name](m, np.array(detail.pose(m)[0])); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for name in sys.argv[3:] or ('FireLight01', 'FireLight02', 'Object42'): folder = os.path.join(out, DUNGEON if name == 'Object42' else MAP); os.makedirs(folder, exist_ok=True); m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
