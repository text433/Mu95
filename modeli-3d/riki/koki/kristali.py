"""kristali.py <Content> <out Content>: the ice crystals of Devias (Object93, Object94).

Every crystal was a bar with four sides and a smooth light.  Now it is cut: six uneven sides with narrow bright edges, a slanted point, and small
crystals that grow at its foot.  Places, lengths and the game's own picture of dark ice stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from celms import Skin
from ozols import find
PLACE = os.path.join('map', '02-Devias', 'objects')
unit = detail.unit


def crystal(s, foot, d, long, r0, r1, tip, uv, rg, sides=6):
    """foot, direction, height of the shoulder, radius below and above, the point; uv = (u from, to, v below, above)."""
    x = unit(np.cross(d, (.31, .9, .2))); y = np.cross(d, x); a = (np.arange(sides) + rg.uniform(-.28, .28, sides)) / sides * 2 * np.pi + rg.uniform(0, 1); w = np.array([1.12, .92]) ; ring = lambda t: (x * np.cos(t) * w[0] + y * np.sin(t) * w[1]); high = long * (1 + rg.uniform(-.16, .10, sides)); u0, u1, v0, v1 = uv; full = np.linalg.norm(tip - foot); cut = .055 * 6 / sides * 2
    low, top, tex = [], [], []
    for k in range(sides):
        for e in (-cut, cut): t = a[k] + e; low.append(foot + ring(t) * r0 - d * .02 * long); top.append(foot + d * high[k] + ring(t) * r1); tex.append(u0 + (u1 - u0) * abs((t / (2 * np.pi) * 2) % 2 - 1))
    n = len(low); axis = lambda p: p - foot - d * ((p - foot) @ d)
    def face(P, T):
        m = np.cross(P[1] - P[0], P[2] - P[0]); m = m if np.linalg.norm(m) > 1e-6 else np.cross(P[2] - P[0], P[-1] - P[0]); c = np.mean(P, 0); m = unit(m); m = m if m @ (axis(c) + d * .2) > 0 else -m; k = [s.point(p, m, t) for p, t in zip(P, T)]; s.face(*k[:3])
        if len(k) == 4: s.face(k[0], k[2], k[3])
    v = lambda p: v0 + (v1 - v0) * np.clip((p - foot) @ d / full, 0, 1)
    for k in range(n):
        l = (k + 1) % n; face([low[k], low[l], top[l], top[k]], [(tex[k], v(low[k])), (tex[l], v(low[l])), (tex[l], v(top[l])), (tex[k], v(top[k]))]); face([top[k], top[l], tip], [(tex[k], v(top[k])), (tex[l], v(top[l])), ((tex[k] + tex[l]) / 2, v(tip))])


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); rg = np.random.default_rng(94); parts = []
    for faces in pieces(q, P):
        fs = [q.f[k] if isinstance(k, (int, np.integer)) else k for k in faces]; i = sorted({k for f in fs for k in f[0][:3]}); t = np.array([q.t[k][:2] for f in fs for k in f[2][:3]]); p = np.unique(P[i].round(2), axis=0); c = p.mean(0); d = np.linalg.svd(p - c)[2][0]; d = d * np.sign(d @ c); h = (p - c) @ d; o = np.argsort(h); p, h = p[o], h[o]; foot = p[:4].mean(0); parts.append((q.v[i[0]][0], foot, unit(p[4:].mean(0) - foot), p, t))
    s = Skin(q, B[0])
    for bone, foot, d, p, t in parts:
        s.bone, s.R, s.o = bone, B[bone][:3, :3], B[bone][:3, 3]; h = (p - foot) @ d; out = np.linalg.norm(p - foot - np.outer(h, d), axis=1); u0, u1, v1, v0 = t[:, 0].min(), t[:, 0].max(), t[:, 1].min(), t[:, 1].max(); r = out[:4].mean() * .93
        crystal(s, foot, d, h[4:7].mean(), r, out[4:7].mean() * 1.02, p[7], (u0, u1, v0, v1), rg)
        if r > 15:                                           # the small ones at its foot
            x = unit(np.cross(d, (.3, .8, .1))); y = np.cross(d, x); start = rg.uniform(0, 6.28)
            for k in range(4):
                a = start + k * 1.7 + rg.uniform(-.3, .3); way = x * np.cos(a) + y * np.sin(a); e = unit(d + way * rg.uniform(.35, .8)); long = h[7] * rg.uniform(.16, .34); f = foot + way * r * .75 + d * h[7] * rg.uniform(.0, .12); crystal(s, f, e, long, long * .17, long * .13, f + e * long * 1.4 + way * long * .05, (u0, u1, v0, (v0 + v1) / 2), rg, 5)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object93', 'Object94'): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
