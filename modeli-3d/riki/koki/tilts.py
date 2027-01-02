"""tilts.py <Content> <out Content>: the log bridges of Lorencia (BridgeStone01) of round logs.

Two logs lie along each side of the bridge, two thinner ones cross below them, and two posts stand in the water.  They had four or five corners;
here they are round, a little uneven and thicker at one end, with a worn edge, the year rings on the cut and the stumps of a few boughs.
The bark keeps its place in the old picture, so the colours are the same.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import MAP, find
from celms import Skin
unit = detail.unit
rg = np.random.default_rng(12)


def log(bark, cut, a, b, radius, us, vs, sides=14, parts=14, along_u=False, boughs=0, sway=.07, rings=(.5, .5, .5, .5)):
    """A round log from a to b; us = the picture on its top and at its bottom, vs = along it, rings = middle and half width of the cut in its picture."""
    a, b = np.array(a, float), np.array(b, float); d = unit(b - a); x = unit(np.cross(d, (0, 0, 1) if abs(d[2]) < .9 else (1, 0, 0))); y = np.cross(d, x); L = np.linalg.norm(b - a); edge = min(radius * .14, L * .05)
    t = np.r_[0, edge / L, np.linspace(0, 1, parts + 1)[1:-1], 1 - edge / L, 1]; top = np.arctan2(y[2], x[2]) if abs(d[2]) < .9 else 0.; ang = top + np.arange(sides + 1) / sides * 2 * np.pi; wave = rg.uniform(0, 6.28, 6); rows, tex = [], []; turn = np.abs((np.arange(sides + 1) / sides + .5) % 1 - .5) * 2
    for i, s in enumerate(t):
        r = radius * (1.03 - .07 * s) * (1 + .035 * np.sin(ang * 2 + wave[0] + s * 2) + .025 * np.sin(ang * 3 + wave[1] - s * 3)) * (1 + .02 * np.sin(s * 11 + wave[2])) * (.9 if i in (0, len(t) - 1) else 1)
        bend = radius * sway * np.sin(s * np.pi * 2 + wave[3]) * np.sin(s * np.pi); rows.append(a + d * L * s + x * bend + (np.cos(ang) * r)[:, None] * x + (np.sin(ang) * r)[:, None] * y)
        u, v = us[0] + (us[1] - us[0]) * turn, np.full(sides + 1, vs[0] + (vs[1] - vs[0]) * s); tex.append(np.c_[v, u] if along_u else np.c_[u, v])
    centre = lambda i: rows[i][:-1].mean(0); bark.grid(rows, tex, lambda i, j, p: p - centre(i))
    for i, out in ((0, -d), (-1, d)):
        ring, c = rows[i], centre(i); R = np.linalg.norm(ring - c, axis=1).max() * 1.04; dip = c - out * radius * .03; sheet = [np.tile(dip, (sides + 1, 1)), c + (ring - c) * .5, ring]
        cut.grid(sheet, [[(rings[0] + rings[2] * ((p - c) @ x) / R, rings[1] + rings[3] * ((p - c) @ y) / R) for p in row] for row in sheet], lambda i_, j, p, out=out: out)
    for _ in range(boughs):
        s, w = rg.uniform(.15, .85), rg.uniform(.15, 1.3); n = np.cos(w) * x * rg.choice((-1, 1)) + np.sin(w) * np.array((0, 0, 1.)); n = unit(n - d * (n @ d)); foot = a + d * L * s + n * radius * .8; r = radius * rg.uniform(.2, .3); rim = unit(np.cross(n, d)); up = np.cross(rim, n); q = np.arange(9) / 8 * 2 * np.pi; high = radius * rg.uniform(.35, .5)
        ring = lambda h, k: foot + n * h + (np.cos(q) * r * k)[:, None] * rim + (np.sin(q) * r * k)[:, None] * up
        stub = [ring(0, 1.7), ring(high * .5, 1.1), ring(high * .9, 1), ring(high, .85)]; v0 = vs[0] + (vs[1] - vs[0]) * s; bark.grid(stub, [[(us[0] + (us[1] - us[0]) * (.2 + .5 * abs(1 - k / 4)), v0 + .02 * j) for k in range(9)] for j in range(4)], lambda i, j, p: p - foot)
        lid = [np.tile(foot + n * high, (9, 1)), ring(high, .85)]; cut.grid(lid, [[(.5, .5)] * 9, [(.5 + .3 * np.cos(k), .5 + .3 * np.sin(k)) for k in q]], lambda i, j, p, n=n: n)


def make(content):
    m = bmd.load(find(os.path.join(content, MAP), 'BridgeStone01.bmd')); B = np.array(detail.pose(m)[0]); cut, bark, post = (Skin(q, B) for q in m.meshes[:3])       # the last mesh is the shadow under it
    log(bark, cut, (61, 200, -13), (61, -200, -13), 23.5, (.03, .39), (0, 1), boughs=3); log(bark, cut, (22, 200, -13), (22, -200, -13), 23.5, (.49, .18), (0, 1), boughs=3)
    log(bark, cut, (64, 176, -43), (64, -174, -104), 10.5, (.03, .39), (0, 1), 10, 9, boughs=2); log(bark, cut, (62, 176, -104), (62, -174, -42), 10.5, (.03, .39), (0, 1), 10, 9, boughs=2)
    for y, v in ((-167.5, (.41, .64)), (171, (.41, .64))): log(post, cut, (68, y, -160), (68, y, -15), 16.5, v, (0, 1), 12, 6, True)
    return m


if __name__ == '__main__':
    content, folder = sys.argv[1], os.path.join(sys.argv[2], MAP); os.makedirs(folder, exist_ok=True)
    m = make(content); bmd.save(m, os.path.join(folder, 'BridgeStone01.bmd')); print('BridgeStone01', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
