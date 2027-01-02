"""resti.py <Content> <out Content>: the iron fences of Lorencia (SteelWall01, 02, 03, HouseEtc03).

The bars were a picture with holes on a flat plane, so from the side the fence had no thickness.  Now
every bar of the picture is a round iron bar with its two collars and its point, at the same place and
as thick as it was drawn, and it wears its own strip of the picture.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from jumts import groups
from ozols import MAP, find
BARS = (98 / 600, 304 / 600, 502 / 600)                     # the middle of the bars in steel_barred_a
# along a bar: row of the picture, half width in the picture (in 600 parts) from the foot to the point
PROFILE = [(.985, 14), (.768, 14), (.762, 28), (.750, 26), (.745, 14), (.276, 14), (.268, 28), (.256, 26), (.248, 14), (.164, 14), (.158, 25), (.142, 23), (.080, 9), (.027, .8)]


def bars(skin, g, sides=6):
    M, n = g['M'], g['n']; u0, v0, u1, v1 = g['shape'].bounds; on = lambda u, v: np.array([u, v, 1]) @ M; across = detail.unit(M[0]); wide = np.linalg.norm(M[0]) / 600; a = np.arange(sides + 1) / sides * 2 * np.pi + np.pi / sides; count = 0
    for i in range(int(np.floor(u0)), int(np.ceil(u1))):
        for c in BARS:
            u = i + c
            if not u0 + .01 < u < u1 - .01: continue
            rows, tex, mid = [], [], []
            for v, w in PROFILE:
                p = on(u, v0 + (v1 - v0) * v); r = w * wide; mid.append(p); rows.append([p + across * np.cos(x) * r + n * np.sin(x) * r for x in a])
                tex.append([(c + (np.cos(x) * w * .76 - 2.4) / 600, v) for x in a])
            first = len(skin.q.n); axis = detail.unit(mid[-1] - mid[0]); skin.grid(rows, tex, lambda i, j, p: p - mid[i] + (mid[i] - mid[i - 1]) * .01 * (i > 0)); count += 1
            for k in range(first, len(skin.q.n)):           # round, but with the light that the flat fence had: the far side stays dark
                w = skin.R @ np.array(skin.q.n[k][2:5]); w = detail.unit((w - axis * (w @ axis) * .8) * .6 + n * .7); skin.q.n[k] = (*skin.q.n[k][:2], *(skin.R.T @ w), *skin.q.n[k][5:])
    return count


def make(content, name):
    m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; planes = groups(m, B, 'steel_barred_a'); q = planes[0]['q']; skin = Skin(q, B[0]); count = 0
    for g in planes: skin.R, skin.o, skin.bone = B[g['bone']][:3, :3], B[g['bone']][:3, 3], g['bone']; count += bars(skin, g)
    return m, len(planes), count


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('SteelWall01', 'SteelWall02', 'SteelWall03', 'HouseEtc03'):
        m, planes, count = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, 'planes', planes, 'bars', count, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
