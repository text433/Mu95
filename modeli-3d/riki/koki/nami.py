"""nami.py <Content> <out Content> [model ...]: round beams for the houses of Lorencia (House01, House03, HouseEtc02), single blocks in their walls.

Every square beam (tile_ston06 in spite of its name is wood) is a hewn log at the same place, as long and as thick as before, with the same picture.
The walls of sandstone have two courses of stones in their picture (tile_ston04); every course stands out of the wall in single blocks with worn
edges.  HouseEtc02 also gets the shingles of jumts.py.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import MAP, find
from apali import pieces
from celms import Skin
from tilts import log
import muri, jumts
unit = detail.unit
COURSES = [(0, 4, 620, 326), (415, 338, 1035, 616)]          # the lower one is shifted, as masons do


def beams(m, B, name='tile_ston06', least=3.):
    """Long square pieces -> logs.  -> how many"""
    q = next(q for q in m.meshes if q.file.lower().startswith(name)); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); at = {}; keep, found = [], []
    for f in q.f:
        for v, t in zip(f[0], f[2]): at.setdefault(v, []).append(q.t[t])
    for faces in pieces(q, P):
        ids = sorted({i for f in faces for i in f[0]}); p = P[ids]; c = p.mean(0); d = np.linalg.svd(p - c)[2][0]; s = (p - c) @ d; r = np.linalg.norm(p - c - s[:, None] * d, axis=1); long, thick = np.ptp(s), r.max() * 2 ** .5
        ends = np.minimum(s - s.min(), s.max() - s).max() < thick * .6
        if len(faces) not in (8, 10, 12) or long < least * thick or not ends: keep += faces; continue
        found.append((c + d * s.min(), c + d * s.max(), thick * .58, q.v[ids[0]][0], [u for i in ids for u in at[i]]))
    old = (list(q.v), list(q.n), list(q.t)); rest = [tuple(tuple(x) if isinstance(x, (list, tuple)) else x for x in f) for f in keep]; logs = []
    for a, b, r, bone, uv in found:
        import copy
        h = copy.copy(q); sk = Skin(h, B[bone], bone); v = np.array(uv)[:, 1]; span = np.linalg.norm(b - a) / 161.; up = b[2] - a[2] > abs(b - a)[:2].max(); foot, top = (a, b) if up else (a, b); k = len(logs)
        log(sk, sk, foot, top, r * 1.06, (.0, .48) if k % 2 else (.48, .0), (.1 * (k % 7), .1 * (k % 7) + span), 10, max(int(np.linalg.norm(b - a) / 26), 4), sway=.30, rings=(.08, .09, .07, .07), boughs=1 if np.linalg.norm(b - a) > 250 and k % 2 else 0); logs.append(h)
    q.v, q.n, q.t = map(list, old); q.f = rest
    for h in logs:
        a, b, c = len(q.v), len(q.n), len(q.t); q.v += h.v; q.n += h.n; q.t += h.t; q.f += [(tuple(i + a for i in f[0]), tuple(i + b for i in f[1]), tuple(i + c for i in f[2]), *f[3:]) for f in h.f]
    return len(found)


def make(content, name):
    m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    n = beams(m, B); wall = [g for g in jumts.groups(m, B, 'tile_ston04') if min(muri.wide(g)) > 10 and abs(g['n'][2]) < .5]; k = sum(muri.stones(jumts.Roof(g['q'], B), g, 2.6, 2.6, 2.6, COURSES, (.47, .535), 1.9) for g in wall)
    sides = [g for g in jumts.groups(m, B, 'tile_wood03') if g['n'][2] > .15] if name == 'HouseEtc02' else []
    if sides: print('  shingles', [jumts.shingles(jumts.Roof(g['q'], B), g) for g in sides])
    print(name, 'beams', n, 'walls', len(wall), 'blocks', k); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('House01', 'House03', 'HouseEtc02'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
