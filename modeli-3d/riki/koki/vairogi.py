"""vairogi.py <Content> <out Content>: the shields with crossed swords of the castle hall of Devias (Object38 with the skull, Object39 with the lion)
and the candle stand (Object57).

The shields were a few flat triangles.  Now they are domed plates with a rim, a rolled edge and rivets, the swords have a blade with a fuller, a
guard with ends, a wound grip and a pommel, and the candle stand is turned, with three bent arms, drip pans and round candles.  Size, place, the
flames and the game's own pictures stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from devmajas import PLACE
from ozols import find
from uguns import lathe
from zimes import bar, smooth
unit = detail.unit


def dome(s, mid, outline, high, uv, back, rings=7):
    """A plate that bulges to the front (-y); outline = points round it (x, y, z), closed."""
    o = np.array(outline, float); o = np.vstack([o, o[:1]]); mid = np.array(mid, float); T = [0, .22, .44, .64, .80, .84, .88, .93, .97, 1.0]; rows, tex = [], []
    for t in T:
        p = mid + (o - mid) * t; p[:, 1] = mid[1] + (o[:, 1] - mid[1]) * t ** 2 - high * (1 - t ** 2) * .25; lift = {.88: 1.5, .93: 2.2, .97: 1.5}.get(t, 0); p[:, 1] -= lift; rows.append(p); tex.append([uv(q) for q in p])
    s.grid(rows, tex, lambda i, j, p: (0, -1, 0)); rim = o.copy(); rim[:, 1] += 1.6; inner = mid + (o - mid) * .9; inner[:, 1] = o[:, 1] + 1.4
    s.grid([rows[-1], rim], [tex[-1], tex[-1]], lambda i, j, p: p - mid); s.grid([rim, inner, np.repeat([mid + [0, back, 0]], len(o), 0)], [[uv(q) for q in r] for r in (rim, inner, inner)], lambda i, j, p: (0, 1, 0))


def rivets(s, points, size, uv):
    for p in points:
        was = getattr(s, 'look', None); s.look = lambda q, z=0: uv; lathe(s, np.array(p, float), np.array([0, -1., 0]), [(-.3, size), (size * .5, size * .8), (size * .85, size * .35), (size * .9, .02)], 7); s.look = was


def sword(s, tip, root, pommel, wide, k):
    """k: where blade, guard, grip and pommel are on the picture."""
    tip, root, pommel = (np.array(p, float) for p in (tip, root, pommel)); d = unit(root - tip); side = unit(np.cross(d, (0, 1, 0))); flat = np.array([0, 1., 0]); long = np.linalg.norm(root - tip); rows, tex = [], []
    for t, w in ((0, .02), (.05, .42), (.13, .80), (.2, .88), (.6, .95), (1, 1)):                     # a hollow ground blade: edge, ridge, fuller, ridge, edge
        c = tip + d * long * t; q = [(-1, 0), (-.34, 1), (0, .45), (.34, 1), (1, 0), (.34, -1), (0, -.45), (-.34, -1), (-1, 0)]; rows.append([c + side * x * wide * w + flat * y * 1.25 * min(1, w * 1.3) for x, y in q]); tex.append([k['blade'](t, x) for x, _ in q])
    s.grid(rows, tex, lambda i, j, p: p - tip - d * ((p - tip) @ d) + flat * .01)
    look, s.look = getattr(s, 'look', None), k['guard']; g = k['span']; bend = d * k.get('bend', 0); line = smooth([root - side * g - bend, root - side * g * .55 - bend * .25, root, root + side * g * .55 - bend * .25, root + side * g - bend], 9); bar(s, line, [2.3, 1.5, 1.6, 2.0, 2.5, 2.0, 1.6, 1.5, 2.3], 6)
    for e in (-1, 1): c = root + side * g * e - bend; lathe(s, c - side * e * 2.2, side * e, [(0, 1.2), (1, 2.4), (2.4, 2.9), (3.8, 2.4), (4.9, .05)], 8)
    if 'cup' in k:                                           # the bell over the hand, and the bow from it to the pommel
        out = side * np.sign(side[0] * (pommel - tip)[0]); s.look = lambda q, z=0: (.38 + .33 * q[1], .36 - .32 * q[2]); lathe(s, root - d * 4, d, [(0, 1.5), (.5, 4.5), (2.2, 7.8), (5, 10.4), (7.6, 11.5), (8.3, 11.6), (7.9, 10.7), (5.4, 9.2), (3, 6.6), (1.6, 1.5)], 14)
        h = pommel - root; bar(s, smooth([root + d * 2.5 + out * 9.5, root + h * .3 + out * 11.5, root + h * .72 + out * 9.5, pommel - d * .5 + out * 1.5], 9), 1.05, 5)
    s.look = k['grip']; h = np.linalg.norm(pommel - root); lathe(s, root, d, [(1, 1.9)] + [(1.5 + (h - 4) * t, 2.0 + .35 * (i % 2) + .5 * np.sin(t * np.pi)) for i, t in enumerate(np.linspace(0, 1, 11))] + [(h - 2, 1.7)], 8)
    s.look = k['pommel']; lathe(s, root + d * (h - 3), d, [(0, 1.5), (.8, 2.8), (2.4, 3.9), (4.2, 3.9), (5.8, 2.8), (6.6, 1.3), (7.0, .05)], 10); s.look = look


def skull(m, P):
    steel, plate = m.meshes; c = np.array([-.2, -4.9, 183.8]); a = np.arange(28) / 28 * 2 * np.pi; s = Skin(plate, np.array(P[2]), 2)
    uv = lambda q: (.5 + (q[0] + .2) / 67.8 * .985, .5 - (q[2] - 183.8) / 67.9 * .985); dome(s, c, [c + [np.cos(t) * 33.9, 0, np.sin(t) * 33.9] for t in a], 45., uv, 2.); rivets(s, [c + [np.cos(t) * 31.2, -2.0, np.sin(t) * 31.2] for t in a[::2]], 1.5, (.5, .02))
    s = Skin(steel, np.array(P[0])); k = dict(blade=lambda t, x: (.89 + x * .045, .95 - .5 * t), guard=lambda q, z=0: (.38 + .1 * q[0], .1), span=11., bend=-5., cup=True, grip=lambda q, z=0: (.1 + .45 * (z / 24 % 1), .9 - .07 * q[2]), pommel=lambda q, z=0: (.38 + .2 * q[0], .36 - .2 * q[2]))
    for e, x in ((1, 0), (-1, -2.6)): i = 0 if e > 0 else 1; s.bone, s.R, s.o = i, np.array(P[i])[:3, :3], np.array(P[i])[:3, 3]; sword(s, (-50.8 * e + x, -1.5, 98.6), (29.5 * e + x, -1.5, 214), (47.5 * e + x, -1.5, 239.5), 2.1, k)


def lion(m, B):
    plate, steel = m.meshes; s = Skin(plate, B); n = lambda a, b, k: [np.array(a, float) + (np.array(b, float) - a) * t for t in np.arange(k) / k]; bow = lambda p: np.array([p[0], -5.5 - 12.5 * max(0, 1 - ((p[0] + .2) / 29) ** 2) * (1 if p[2] > 160 else .75), p[2]])
    o = [bow(p) for p in n((-28.4, 0, 221.3), (-28.0, 0, 205), 2) + n((-28.0, 0, 205), (-23.1, 0, 176.5), 3) + n((-23.1, 0, 176.5), (-12, 0, 153), 3) + n((-12, 0, 153), (.5, 0, 142.6), 2) + n((.5, 0, 142.6), (13, 0, 153), 2) + n((13, 0, 153), (24.4, 0, 176.5), 3) + n((24.4, 0, 176.5), (27.2, 0, 205), 3) + n((27.2, 0, 205), (27.5, 0, 221.3), 2) + n((27.5, 0, 221.3), (.5, 0, 224.0), 4) + n((.5, 0, 224.0), (-28.4, 0, 221.3), 4)]
    uv = lambda q: (np.clip(.515 + q[0] / 56.5, .01, .99), np.clip((223.9 - q[2]) / 81, .01, .99)); dome(s, (0, -19.5, 188), o, 8., uv, 9.); rivets(s, [np.array([p[0] * .95, p[1] - 1.9, 188 + (p[2] - 188) * .95]) for p in o[::2]], 1.35, (.3, .30))
    s = Skin(steel, B); k = dict(blade=lambda t, x: (.01 + .79 * t, .515 + x * .2), guard=lambda q, z=0: (.825, .5 + .4 * q[0]), span=17., bend=3., grip=lambda q, z=0: (.85 + .09 * (z / 24 % 1), .51 - .09 * q[2]), pommel=lambda q, z=0: (.98, .51 - .07 * q[2]))
    for e, x in ((1, 0), (-1, -2.6)): sword(s, (-46.1 * e + x, -1.5, 125.5), (32.9 * e + x, -1.5, 219.8), (48.8 * e + x, -1.5, 238.6), 8.6, k)


def candles(m, B):
    gold, flame = m.meshes; s = Skin(gold, B); up = np.array([0, 0, 1.]); c = np.array([.1, -.2, 0]); s.look = lambda q, z=0: (.50 + .07 * q[0], .62 + .3 * abs(z / 34 % 2 - 1))
    for a in np.arange(3) * 2 * np.pi / 3 + np.pi / 2: w = np.array([np.cos(a), np.sin(a), 0]); bar(s, smooth([c + w * r + up * z for r, z in ((1.5, -92), (6, -96), (10, -106), (12.5, -117), (16.2, -121.6), (19.0, -120.6), (18.6, -117.4), (16.6, -117.6))], 13), np.r_[np.linspace(2.0, 1.7, 9), 1.6, 1.5, 1.3, 1.1], 6)
    lathe(s, c, up, [(-106, .05), (-105, 1.7), (-102, 2.5), (-99, 1.6), (-96, 3.6), (-92, 4.2), (-88, 3.6), (-86, 2.0), (-82, 2.7), (-79, 1.9), (-46, 1.8), (-44, 2.9), (-41, 3.5), (-38, 2.9), (-36, 1.8), (-6, 1.8), (-4, 2.9), (-1, 3.5), (2, 2.9), (4, 1.8), (20, 1.8), (23, 3.4), (26.5, 4.3), (30, 3.4), (33, 1.9), (47, 1.8)], 8)
    for e in (-1, 0, 1):
        x = {-1: -15.1, 0: 0, 1: 15.2}[e]; low = 46. if e else 50.; foot = c * (0, 1, 0) + np.array([x, 0, 0])
        if e: bar(s, smooth([c + up * 26, c + np.array([x * .55, 0, 27.5]), c + np.array([x * .96, 0, 34]), foot + up * low], 9), 1.6, 6)
        lathe(s, foot, up, [(low - 3, 1.5), (low - 1, 2.2), (low, 4.9), (low + 1.2, 5.9), (low + 2.2, 6.1), (low + 1.9, 5.3), (low + .9, 3.5)], 12); top = 65.9 if e else 71.7; was, s.look = s.look, lambda q, z=0: (.09 + .07 * q[0], .96 - .6 * (z - low) / (top - low)); lathe(s, foot, up, [(low + .8, 3.4), (low + 4, 3.3), (top - 4, 3.2), (top - 1.5, 3.5), (top - .4, 3.1), (top, 2.2), (top - .8, 1.0), (top - .9, .05)], 10); s.look = was


def make(content, name): m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); P = detail.pose(m); {'Object38': skull, 'Object39': lion, 'Object57': candles}[name](m, P if name == 'Object38' else np.array(P[0])); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object38', 'Object39', 'Object57'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
