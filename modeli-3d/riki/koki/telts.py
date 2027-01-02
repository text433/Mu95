"""telts.py <Content> <out Content>: the awnings of the market of Lorencia (Tent01).

The cloth was a few flat pieces on four square beams.  It hangs in one smooth sheet through the same corners, tight at the posts and slack between
them, with folds, a hem and a ragged lower edge; the posts are round hewn trunks that lean as little as before, and ropes tie the cloth to them.
Both pictures stay, so the colours do too.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import MAP, find
from celms import Skin
from tilts import log
rg = np.random.default_rng(44)


def make(content):
    m = bmd.load(find(os.path.join(content, MAP), 'Tent01.bmd')); B = np.array(detail.pose(m)); cloth, wood = m.meshes; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in cloth.v]); W = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in wood.v]).reshape(4, 8, 3); posts = [(w[:, 0].mean(), w[:, 1].mean(), w[:, 2].min(), w[:, 2].max()) for w in W]
    f = lambda x, y: np.stack([np.ones_like(x), x, y, x * x, y * y, x * y, x * y * y, x * x * y, x ** 3, x * x * y * y], -1); x, y = P[:, 0] / 155, P[:, 1] / 201; fit = np.linalg.lstsq(f(x, y), P[:, 2], rcond=None)[0]; left = P[:, 2] - f(x, y) @ fit; print('off by', np.abs(left).max().round(1))
    bones = cloth.v[0][0], wood.v[0][0]; skin, post = Skin(cloth, B[bones[0]], bones[0]), Skin(wood, B[bones[1]], bones[1]); nx, ny = 23, 29; sx, sy = np.meshgrid(np.linspace(-1, 1, nx), np.linspace(-1, 1, ny), indexing='ij'); ph = rg.uniform(0, 6.28, 8)
    px, py = sx * (1 - .035 * (1 - sy ** 2)), sy * (1 - .030 * (1 - sx ** 2)); z = f(px, py) @ fit; X, Y = px * 155 + .9, py * 201 - .5          # the edges draw in between the posts
    slack = (1 - sx ** 2) * .6 + (1 - sy ** 2) * .4; z += slack * (1.5 * np.sin(Y / 15 + ph[0] + .6 * np.sin(X / 40)) + 1.0 * np.sin(Y / 8.5 + ph[1] + X / 60)) * .8
    for i, (cx, cy, _, _) in enumerate(posts):               # folds run from every post into the cloth
        d = np.hypot(X - cx, Y - cy); a = np.arctan2(Y - cy, X - cx); z += 3.2 * np.exp(-d / 62) * np.clip(d / 18, 0, 1) * np.cos(a * 9 + ph[2 + i]) + 5 * np.exp(-(d / 26) ** 2)
    G = np.stack([X, Y, z], -1); tex = np.stack([np.abs(py) * .98, .49 * (1 - np.abs(px))], -1); skin.grid(G, tex, lambda i, j, p: (0, 0, 1))
    for ring, uv, out in ((G[0], tex[0], (-1, 0, 0)), (G[-1], tex[-1], (1, 0, 0)), (G[:, 0], tex[:, 0], (0, -1, 0)), (G[:, -1], tex[:, -1], (0, 1, 0))):          # hem and ragged edge: finer than the cloth itself
        n = (len(ring) - 1) * 2 + 1; s = np.linspace(0, len(ring) - 1, n); R = np.stack([np.interp(s, range(len(ring)), ring[:, k]) for k in range(3)], -1); U = np.stack([np.interp(s, range(len(ring)), uv[:, k]) for k in range(2)], -1); out = np.array(out, float); long = 7.5 + 2.2 * np.sin(s * 1.1 + ph[6]) + rg.uniform(-2.6, 2.6, n); curl = np.sin(s * 1.9 + ph[7])[:, None] * out * 1.3
        down = np.array([0, 0, -1.]); side = 1 if abs(out[1]) else -1; shift = np.array([.03, 0]) if abs(out[1]) else np.array([0, .03]); skin.grid([R, R + out * 1.5 + down * .9, R + out * 1.2 + down * 3.2 + curl * .4, R + out * 1.0 + down * long[:, None] + curl], [U, U - shift * .3, U - shift * .8, U - shift * (long / 4)[:, None]], lambda i, j, p, out=out: out + (0, 0, .5 if i < 2 else .1))
    for cx, cy, low, high in posts:
        lean = rg.uniform(-2.2, 2.2, 2); log(post, post, (cx + lean[0], cy + lean[1], low - 4), (cx, cy, high), 8.3, (0, .30), (1.93, -.93), 10, 9, sway=.20, rings=(.08, .09, .07, .07)); k = np.argmin(np.hypot(X - cx, Y - cy)); top = z.ravel()[k]
        for j, (h, tilt) in enumerate(((top + 2.6, .10), (top - 4.8, -.10))):                       # the rope, a turn above and one below the cloth
            a = np.linspace(0, 2 * np.pi, 11); w = rg.uniform(0, 6.28); skin.limb(np.c_[cx + np.cos(a) * 9.3, cy + np.sin(a) * 9.3, h + 9 * tilt * np.sin(a + w)], [2.1] * 11, 5, (.30, .36), (.10, .42))
    return m


if __name__ == '__main__':
    content, folder = sys.argv[1], os.path.join(sys.argv[2], MAP); os.makedirs(folder, exist_ok=True)
    m = make(content); bmd.save(m, os.path.join(folder, 'Tent01.bmd')); print('Tent01', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
