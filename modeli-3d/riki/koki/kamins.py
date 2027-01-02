"""kamins.py <Content> <out Content>: the fireplace, the chimney and the burning logs of Devias (Object37, Object97, Object67) and those of Lorencia (Bonfire01).

Their stones were painted on flat sides.  Now every stone is cut out of the picture along its own joints and stands out by itself, as on the walls
of the houses (devmajas.py).  The logs were square bars; now they are round, with bark that is split along and a cut end.  Sizes, places and the picture stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, mufiles, muri
from apali import pieces
from celms import Skin
from devmajas import PLACE, cut_stones, rubble
from ozols import find


LORENCIA = os.path.join('map', '00-Lorencia', 'objects')


def logs(m, B):
    wood, glow = m.meshes; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in wood.v]); all_ = [P[sorted({k for x in g for k in x[0][:3]})] for g in pieces(wood, P)]; s, h = (Skin(q, B[q.v[0][0]], q.v[0][0]) for q in m.meshes); rg = np.random.default_rng(67)
    for p in all_:
        a, b = p[:4].mean(0), p[4:].mean(0); d = detail.unit(b - a); x = detail.unit(p[0] - a - d * ((p[0] - a) @ d)); y = np.cross(d, x); size = np.linalg.norm(p[:4] - a, axis=1).mean() * .93; n, rows = 14, 9; z = np.linspace(0, 1, rows); k = np.arange(n + 1) / n * 2 * np.pi
        ridge = rg.uniform(-.13, .1, n); ridge[rg.integers(0, n, 3)] = -.24; wave = rg.uniform(-.06, .06, (rows, n)); R = size * (1 + ridge + wave) * np.interp(z, [0, .12, 1], [.72, .97, 1.04])[:, None]; R = np.c_[R, R[:, 0]]; bend = np.sin(np.pi * z)[:, None] * (x * rg.uniform(-2, 2) + y * rg.uniform(-2, 2))
        mid = a + (b - a) * z[:, None] + bend; way = np.cos(k)[:, None] * x + np.sin(k)[:, None] * y; out = lambda i, j, q: q - mid[i]; tex = [[(j / n, .03 + .94 * v) for j in range(n + 1)] for v in z]
        s.grid(mid[:, None] + R[:, :, None] * way, tex, out)
        for i, c, v in ((0, -d, .03), (rows - 1, d, .9)): s.grid([mid[i] + w * R[i][:, None] * way for w in (1, .5, .02)], [[(.5 + .32 * w * np.cos(t), v - .12 * w * (i > 0) * (1 + np.sin(t)) / 2) for t in k] for w in (1, .5, .02)], lambda *_, c=c: c)
        t = rows - 2; h.grid((mid[:, None] + (R[:, :, None] + .7) * way)[:t], np.array([[(j / n, .03 + .94 * v) for j in range(n + 1)] for v in z])[:t], out)
        h.grid([mid[0] - d * .7 + w * (R[0][:, None] + .7) * way for w in (1, .02)], [[(j / n, .05) for j in range(n + 1)]] * 2, lambda *_: -d)


def make(content, name, shapes):
    m = bmd.load(find(os.path.join(content, PLACE if name != 'Bonfire01' else LORENCIA), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; rg = np.random.default_rng(int(name[-2:])); tell = []
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    if name in ('Object67', 'Bonfire01'): logs(m, B)
    for g in jumts.groups(m, B, 'house_stone'):
        if min(muri.wide(g)) > 9 and g['n'][2] > -.8: tell.append(rubble(jumts.Roof(g['q'], B), g, shapes, rg, 2.6))
    print(name, tell); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); shapes = cut_stones(mufiles.read(find(os.path.join(content, PLACE), 'house_stone_out.OZJ')))
    for name in sys.argv[3:] or ('Object37', 'Object97', 'Object67', 'Bonfire01'):
        m = make(content, name, shapes); to = folder if name != 'Bonfire01' else os.path.join(out, LORENCIA); os.makedirs(to, exist_ok=True); bmd.save(m, os.path.join(to, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
