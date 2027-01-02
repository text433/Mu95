"""krogs.py <Content> <out Content>: the chairs, tables and stools of the tavern of Lorencia (Furniture03, 04, 06, 07)
and the same chair, table and half table in Devias (Object41, Object42, Object47), which have pictures of their own.

Made of boxes before; now the legs are turned on a lathe, the posts of the back have a carved head, the
seat is a worn board with round edges, the rail is arched, and the carved back is as thick as a board.
The tables and the stool have turned legs and round edges too, and what had six corners is round.
Size, place and the parts of the game's own picture stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from ozols import MAP, find
DEVIAS = os.path.join('map', '02-Devias', 'objects'); TWIN = {'Object41': 'Furniture06', 'Object42': 'Furniture03', 'Object47': 'Furniture04'}
# where the parts of a chair are on its picture (u, v from and to): post, leg, top of the seat, its edge, rail
CHAIR = {'Furniture06': ((.55, .64, .2, .9), (.14, .18, .7, .33), (.23, .46, .44, .67), (.60, .68, .12, .66), (.74, .98, .02, .09)),
         'Object41': ((.55, .64, .17, .99), (.55, .64, .85, .01), (.68, .90, .43, .66), (.33, .40, .15, .69), (.56, .92, .52, .83))}
# height (0 foot, 1 top), half width, how square (2 round, 9 square)
LEG = [(0, 2.3, 2), (.03, 2.9, 2), (.07, 2.9, 2), (.10, 2.1, 2), (.30, 2.7, 2), (.52, 3.5, 2), (.60, 3.6, 2), (.63, 2.5, 2), (.66, 3.5, 2), (.69, 3.5, 2), (.71, 2.7, 2), (.74, 3.9, 8), (.77, 4.2, 9), (1, 4.2, 9)]
POST = [(0, 3.1, 9), (.05, 3.5, 9), (.33, 4.0, 9), (.47, 4.0, 9), (.49, 3.3, 5), (.51, 3.7, 3), (.55, 3.5, 3), (.80, 3.1, 3), (.84, 3.0, 2), (.855, 3.9, 2), (.875, 3.9, 2), (.89, 2.7, 2), (.91, 3.2, 2), (.945, 4.1, 2), (.975, 3.4, 2), (1, .2, 2)]


def turned(skin, foot, top, shape, us, vs, sides=12, size=1.):
    a = np.arange(sides + 1) / sides * 2 * np.pi + np.pi / sides; c, s = np.cos(a), np.sin(a); rows, tex = [], []; foot, top = np.array(foot, float), np.array(top, float); axis = lambda t: foot + (top - foot) * t
    for t, r, p in shape:
        k = r * size / (np.abs(c) ** p + np.abs(s) ** p) ** (1 / p); rows.append(axis(t) + np.c_[c * k, s * k, np.zeros(len(a))])
        w = np.abs((a / (np.pi / 2) - .5) % 2 - 1); tex.append(np.c_[us[0] + (us[1] - us[0]) * w, np.full(len(a), vs[0] + (vs[1] - vs[0]) * t)])      # the strip of the picture there and back, without a seam
    skin.grid(rows, tex, lambda i, j, p: (p - axis(shape[i][0])) * (1, 1, 0) + (0, 0, .3 if i == len(shape) - 1 else 0))


def seat(skin, top_at, edge_at):
    a, b, c, d = top_at; e, f, g, h = edge_at
    xs = np.array([-21, -19.8, -14, -6, 0, 6, 14, 19.8, 21.]); ys = np.array([-27, -25.6, -18, -8, 2, 12, 22, 27, 28.]); edge = lambda v, lo, hi: np.clip(min(v - lo, hi - v) / 1.3, 0, 1)
    top = [[(x * (1.03 - .05 * (y + 27) / 55), y, 50.6 - 1.5 * (1 - edge(x, -21, 21)) - 1.5 * (1 - edge(y, -27, 28)) - 1.7 * np.exp(-((x / 12) ** 2 + ((y + 2) / 15) ** 2))) for x in xs] for y in ys]
    skin.grid(top, [[(a + (b - a) * (x + 21) / 42, c + (d - c) * (28 - y) / 55) for x in xs] for y in ys], lambda i, j, p: (0, 0, 1))
    ring = [top[0][k] for k in range(9)] + [top[k][8] for k in range(1, 9)] + [top[8][k] for k in range(7, -1, -1)] + [top[k][0] for k in range(7, -1, -1)]; ring = np.array(ring); mid = np.array([0, 0, 45]); along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(ring[:, :2], axis=0), axis=1))]); rows, tex = [], []
    for z, out, u in ((None, 0, e), (47.2, .8, e + (f - e) * .3125), (44, .6, e + (f - e) * .625), (41.4, -1.2, f)):
        r = ring.copy(); r[:, :2] += np.array([detail.unit(np.array([x / 21, y / 27]) ** 5) for x, y in ring[:, :2]]) * out
        if z is not None: r[:, 2] = z
        rows.append(r); tex.append([(u, g + (h - g) * abs((s / 97.) % 2 - 1)) for s in along])
    skin.grid(rows, tex, lambda i, j, p: (p - mid) * (1, 1, 0))


def board(skin, ring, place, edge, low, high, soft=1.6):
    """A board with a round edge: ring = its outline, place(x, y) and edge(s, 0..1) = the picture on top and at the side (s = 0..1 along the outline)."""
    ring = np.array(ring, float); c = ring[:-1].mean(0); along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(ring, axis=0), axis=1))]); along /= along[-1]; away = np.roll(ring[:-1], -1, 0) - np.roll(ring[:-1], 1, 0); away = np.c_[away[:, 1], -away[:, 0]]; away *= np.sign((away * (ring[:-1] - c)).sum(1))[:, None]; away /= np.linalg.norm(away, axis=1)[:, None]; away = np.r_[away, away[:1]]
    at = lambda inset, z: np.c_[ring - away * inset, np.full(len(ring), z)]; sheet = [np.tile([*c, high], (len(ring), 1)), at(soft * 2.2, high), at(soft * .35, high - soft * .35)]
    skin.grid(sheet, [[place(*p[:2]) for p in r] for r in sheet], lambda i, j, p: (0, 0, 1))
    rim = [at(soft * .35, high - soft * .35), at(0, high - soft), at(0, low + soft), at(soft, low), at(soft * 5, low)]; skin.grid(rim, [[edge(s, v) for s in along] for v in (0, .15, .85, 1, 1)], lambda i, j, p: (*away[j], (.5, .1, -.1, -.8, -2)[i]))


def table(skin):
    xs, ys = np.linspace(-102, 102, 9), np.linspace(-52, 51.5, 6); ring = [(x, -52) for x in xs] + [(102, y) for y in ys[1:]] + [(x, 51.5) for x in xs[::-1][1:]] + [(-102, y) for y in ys[::-1][1:]]
    board(skin, ring, lambda x, y: (.57 - .56 * (y + 52) / 103.5, .54 - .54 * (x + 102) / 204), lambda s, v: (.1 - .08 * v, .17 + .55 * abs((s * 2) % 2 - 1)), 78, 87.3)
    for x in (-66, 65):
        for y in (-1, 1): turned(skin, (x, 29 * y - .5, 0), (x, 9.5 * y - .5, 78), LEG, (.68, .78), (.81, .01), size=1.5)


def half_table(skin):
    a = np.linspace(np.pi, 2 * np.pi, 19); ring = [(-5 + 102 * np.cos(x), 100.5 * np.sin(x)) for x in a] + [(x, 0) for x in (62, 29, -5, -39, -73)] + [(-107, 0)]; share = .61       # the arc is that part of the outline
    board(skin, ring, lambda x, y: (.56 + .54 * y / 100.5, (x + 107) / 204), lambda s, v: ((.68 * abs(1 - 2 * s / share) if s < share else .5), .23 + .07 * v), 78, 86.3)
    turned(skin, (0, -26, 0), (0, -26, 79), [(0, 21, 5), (.05, 22, 5), (.09, 20, 4), (.12, 15, 3), (.17, 11.5, 2), (.20, 13.5, 2), (.23, 11, 2), (.38, 10.6, 2), (.55, 8.2, 2), (.74, 7, 2), (.80, 9.5, 2), (.84, 7.5, 2), (.93, 10, 2), (1, 14, 2)], (.81, .99), (.43, 0), 16)


def stool(skin):
    a = np.linspace(0, 2 * np.pi, 25); board(skin, [(-1.5 + 19.8 * np.cos(x), .3 + 18.4 * np.sin(x)) for x in a], lambda x, y: (.43 + .28 * (x + 21) / 39, .51 - .135 * y / 17), lambda s, v: (.07 + .56 * abs((s * 2) % 2 - 1), .45 + .16 * v), 42, 51, 1.8)
    for foot, top in (((-21, 0, 0), (-8, 0, 43)), ((8.5, -17, 0), (1.5, -7, 43)), ((8.5, 17, 0), (2.5, 6.5, 43))): turned(skin, foot, top, LEG, (.78, .96), (.94, .03), 10, 1.15)


def make(content, name):
    old = TWIN.get(name, name); folder = os.path.join(content, DEVIAS if name in TWIN else MAP); m = bmd.load(find(os.path.join(folder), name + '.bmd')); B = np.array(detail.pose(m)[0])
    if name == 'Object47': B[:2, 3] -= 6, 26.2                                # it stands a little aside
    if old != 'Furniture06': {'Furniture03': table, 'Furniture04': half_table, 'Furniture07': stool}[old](Skin(m.meshes[0], B)); return m
    q, back = m.meshes; B[1, 3] += 2.744 * (name == 'Object41'); skin = Skin(q, B); post, leg, top, side, rail = CHAIR[name]       # the chair of Devias stands a little further back
    for x in (-16.3, 16.3): turned(skin, (x, 25, 0), (x, 25, 111.5), POST, post[:2], post[2:]); turned(skin, (x, -20, 0), (x, -20, 42), LEG, leg[:2], leg[2:])
    seat(skin, top, side)
    xs = np.linspace(-13.5, 13.5, 8); arch = lambda x: 3.4 * (1 - (x / 13.5) ** 2)                     # the rail over the back, and a low one under it
    for z, high, lift in ((95, 6, arch), (57.5, 4, lambda x: 0)):
        section = [(21.9, 0), (21.3, .25), (21.3, .8), (22.2, 1), (27.4, 1), (28.2, .8), (28.2, .2), (27.4, 0), (21.9, 0)]
        rows = [[(x, y, z + lift(x) * (.4 + .6 * h) + high * h) for x in xs] for y, h in section]; tex = [[(rail[0] + (rail[1] - rail[0]) * k / 8, rail[2] + (rail[3] - rail[2]) * (x + 13) / 26) for x in xs] for k in range(9)]
        mid = lambda x: np.array([x, 24.8, z + lift(x) * .7 + high / 2]); skin.grid(np.transpose(rows, (1, 0, 2)), np.transpose(tex, (1, 0, 2)), lambda i, j, p: p - mid(p[0]))
    card = Skin(back, B)
    for y, way in ((23.4, -1), (26.4, 1)): card.grid([[(-13.5, y, 97), (0, y, 99.5), (13.5, y, 97)], [(-13.5, y, 60), (0, y, 60), (13.5, y, 60)]], [[(0, 0), (.5, 0), (1, 0)], [(0, 1), (.5, 1), (1, 1)]], lambda i, j, p: (0, way, .15))
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for name in sys.argv[3:] or ('Furniture03', 'Furniture04', 'Furniture06', 'Furniture07', 'Object41', 'Object42', 'Object47'):
        folder = os.path.join(out, DEVIAS if name in TWIN else MAP); os.makedirs(folder, exist_ok=True)
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
