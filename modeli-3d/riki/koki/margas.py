"""margas.py <Content> <out Content>: the snowy rails of Devias (Object15): a round log on two round posts, with real snow on top.

The old rail was a box with the snow painted on it.  The picture stays, so wood and snow keep their colours; the snow on the log, with an uneven
edge, and the small drifts at the feet of the posts are shapes of their own.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import find
from celms import Skin
from tilts import log
PLACE = os.path.join('map', '02-Devias', 'objects')
rg = np.random.default_rng(5)


def waves(n, *lengths):
    """A smooth uneven line of n values round 0."""
    s = np.linspace(0, 1, n); return sum(np.sin(s * 2 * np.pi * l + rg.uniform(0, 6.28)) / (i + 1) for i, l in enumerate(lengths)) / sum(1 / (i + 1) for i in range(len(lengths)))


def snow_on(skin, a, b, radius, deep, parts=26, across=7):
    """Snow along the top of a log from a to b."""
    a, b = np.array(a, float), np.array(b, float); thick, left, right = deep * (1 + .45 * waves(parts, 2.3, 5.1, 9)), 58 + 20 * waves(parts, 3.1, 7.3, 11), 58 + 20 * waves(parts, 2.7, 6.1, 12); rows, tex = [], []
    for i, s in enumerate(np.linspace(0, 1, parts)):
        end = np.clip(min(s, 1 - s) * 14, 0, 1) ** .5; A = np.radians(np.linspace(-left[i], right[i], across)); t = np.linspace(-1, 1, across); r = radius * .97 + thick[i] * end * (1 - t ** 4) - .4 * np.abs(t) ** 4
        rows.append(a + (b - a) * s + np.c_[np.zeros(across), np.sin(A) * r, np.cos(A) * r]); tex.append([(-.43 + 1.85 * s, .03 + .07 * abs(k)) for k in t])
    skin.grid(rows, tex, lambda i, j, p: (0, p[1] - a[1], p[2] - a[2] + 1))


def drift(skin, x, y, wide, high):
    """A little snow at the foot of a post."""
    a = np.arange(15) / 14 * 2 * np.pi; rim = wide * (1 + .22 * np.sin(a * 2 + rg.uniform(0, 6)) + .12 * np.sin(a * 3 + rg.uniform(0, 6))); rows, tex = [], []
    for k, z in ((1, -4), (.82, high * .25), (.55, high * .75), (.3, high)): rows.append(np.c_[x + np.cos(a) * rim * k, y + np.sin(a) * rim * k, np.full(15, z)]); tex.append([(.10 + .07 * np.cos(b) * k, .88 + .07 * np.sin(b) * k) for b in a])
    skin.grid(rows, tex, lambda i, j, p: (p[0] - x, p[1] - y, 12))


def make(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object15.bmd')); s = Skin(m.meshes[0], np.array(detail.pose(m)[0])); cut = (.42, .50, .10, .14)
    log(s, s, (-110, 0, 102.5), (109, 0, 103), 9.2, (.16, .71), (-.43, 1.42), 12, 12, True, sway=.35, rings=cut); snow_on(s, (-106, 0, 102.5), (105, 0, 103), 9.2, 5)
    for x in (-63, 52.5): log(s, s, (x, -2, -6), (x, -2, 97), 6.6, (.78, .97), (.02, .97), 10, 7, True, sway=.15, rings=cut); drift(s, x, -2, 15, 6)
    return m


if __name__ == '__main__':
    content, folder = sys.argv[1], os.path.join(sys.argv[2], PLACE); os.makedirs(folder, exist_ok=True)
    m = make(content); bmd.save(m, os.path.join(folder, 'Object15.bmd')); print('Object15', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
