"""karatavas.py <Content> <out Content>: the crate with scrap iron of Lorencia (House02), its gallows (Hanging01) and the ladder (Stair01), from single boards.

The boards were painted on flat plates.  Now every board of the picture stands out by itself between the joints of the picture, the iron bands of the crate
lie on them, and the rungs of the ladder are round.  Every piece takes its colours from its own place in the picture.
Afterwards: arpuse.py --fix Stair01.bmd (some rungs come out wound the wrong way round).
"""
import os, sys
import numpy as np
from shapely.geometry import box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, apali
from devmajas import prism
from ozols import find
PLACE = os.path.join('map', '00-Lorencia', 'objects'); unit = detail.unit
JOINT = (0, .0925, .1875, .2825, .3775, .4625, .5575, .6525, .75, .845, .9425, 1)          # between the boards in the picture of the barrel
FLOOR = (.05, .105, .17, .22, .275)                                                       # between the boards in the picture of the cart


def crate(m, B):
    n = 0; rg = np.random.default_rng(3)
    for g in jumts.groups(m, B, 'drum'):
        u0, v0, u1, v1 = g['shape'].bounds; r = jumts.Roof(g['q'], B)
        if v1 - v0 < .3 or u1 - u0 < .3: continue
        for a, b in zip(JOINT, JOINT[1:]): n += prism(r, g, box(a + .006, max(v0, .405), b - .006, min(v1, .942)), rg.uniform(1.2, 2.6), 1.1, flat=.5, plain=True)
        if v1 > .99:
            for a, b in ((.352, .414), (.938, 1.0)): prism(r, g, box(-.01, a, 1.01, b), 4.0, 1.0, flat=.5, plain=True)
    return n


def gallows(m, B):
    n = 0; rg = np.random.default_rng(5)
    for g in jumts.groups(m, B, 'horse_drawn_01'):
        u0, v0, u1, v1 = g['shape'].bounds; M = g['M']; wide, high = np.linalg.norm(M[0]) * (u1 - u0), np.linalg.norm(M[1]) * (v1 - v0); r = jumts.Roof(g['q'], B)
        if min(wide, high) < 11: continue
        if min(wide, high) > 150: cuts = [(u0, a, u1, b) for a, b in zip(FLOOR, FLOOR[1:])]
        elif min(wide, high) < 27: cuts = [(u0, v0, u1, v1)]
        else: k = max(2, round(high / 17)); cuts = [(u0, v0 + (v1 - v0) * i / k, u1, v0 + (v1 - v0) * (i + 1) / k) for i in range(k)]
        for a, b, c, d in cuts:
            gv = 1.5 / high * (v1 - v0) if len(cuts) > 1 else 0
            if min(wide, high) > 150:                       # the floor: half boards, their joints lie by turns
                mid = a + (c - a) * rg.uniform(.3, .7); gu = 1.5 / wide * (u1 - u0); parts = [(a, mid - gu), (mid + gu, c)]
            else: parts = [(a, c)]
            for p, q in parts: n += prism(r, g, box(p - (.01 if p == u0 else 0), b + gv - (.01 if b == v0 else 0), q + (.01 if q == u1 else 0), d - gv + (.01 if d == v1 else 0)), rg.uniform(1.6, 5.) if min(wide, high) > 27 else 2., 1.6, flat=.5, plain=True)
    return n


def ladder(m, B):
    """Round rungs with a groove where they enter the posts; the posts get their edges worn."""
    q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); keep = []; n = 0
    def put(p, k, t, bone=0): R, o = B[bone][:3, :3], B[bone][:3, 3]; q.v.append((bone, 0, *(R.T @ (p - o)))); q.n.append((bone, 0, *(R.T @ k), 0, 0)); q.t.append(tuple(float(x) for x in t)); return len(q.v), len(q.n), len(q.t)
    q.v, q.n, q.t = list(q.v), list(q.n), list(q.t)
    for fs in apali.pieces(q, P):
        ids = sorted({i for f in fs for i in f[0]}); lo, hi = P[ids].min(0), P[ids].max(0); uv = np.array([q.t[t] for f in fs for t in f[2]]); a, b = uv.min(0), uv.max(0)
        if hi[2] - lo[2] > 50: keep += fs; continue
        n += 1; c = (lo + hi) / 2; rows = []; x = np.r_[0, .05, .07, np.linspace(.14, .86, 7), .93, .95, 1]
        for s in x:
            rad = 3.0 * (1 + .10 * np.sin(s * 9 + n) + (.35 if s in (.05, .95) else 0)); rows.append([put(np.array([lo[0] + (hi[0] - lo[0]) * s, c[1] + np.cos(w) * rad, c[2] + np.sin(w) * rad - .9 * np.sin(np.pi * s)]), np.array([0, np.cos(w), np.sin(w)]), (a[0] + (b[0] - a[0]) * s, a[1] + (b[1] - a[1]) * abs((w / np.pi) % 2 - 1))) for w in np.arange(11) * np.pi / 5])
        for s in range(len(x) - 1):
            for j in range(10):
                for t in ((rows[s][j], rows[s][j + 1], rows[s + 1][j + 1]), (rows[s][j], rows[s + 1][j + 1], rows[s + 1][j])): keep.append(tuple(tuple(p[i] - 1 for p in t[::-1]) for i in range(3)) + (b'',))
    q.f = keep
    for g in jumts.groups(m, B, 'tile_wood01'):
        u0, v0, u1, v1 = g['shape'].bounds
        if max(np.linalg.norm(g['M'][0]) * (u1 - u0), np.linalg.norm(g['M'][1]) * (v1 - v0)) > 200: prism(jumts.Roof(q, B), g, g['shape'], 1.3, 1.3, flat=.5, plain=True)
    return n


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name, make in (('House02', crate), ('Hanging01', gallows), ('Stair01', ladder)):
        m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]
        for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
        rest = [q for q in m.meshes if q.file.lower().startswith('steel')]; whole = m.meshes; m.meshes = rest; rest and detail.refine(m); m.meshes = whole
        print(name, make(m, B), [(q.file, len(q.v), len(q.f)) for q in m.meshes]); bmd.save(m, os.path.join(folder, name + '.bmd'))
