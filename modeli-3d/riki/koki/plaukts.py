"""plaukts.py <Content> <out Content>: the bookshelf and the painting of Devias (Object96, Object98).

Three books were one box with three backs painted on it.  Now every book stands by itself: a round back with raised bands, covers that stand over the
pages, and its own height.  The boards of the shelf have worn edges.  The open book and the feather, sizes and pictures stay.
The frame of the painting was one bent strip; now it is a moulding with a bead, a groove and a round middle.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from apali import pieces
from celms import Skin
from devmajas import PLACE
from ozols import find
unit = detail.unit
BACKS = {'many': ((.285, .415, 0, .49), (.415, .53, 0, .49), (.535, .65, 0, .49)), 'blue': ((.545, .655, .51, .99),)}      # where the backs are in the picture
COVER = {.285: (.30, .46, .60, .90), .415: (.22, .30, .62, .92), .535: (.72, .92, .10, .40), .545: (.72, .92, .74, .92)}


def book(s, at, X, Y, Z, w, h, deep, back, rg):
    """at: the lower left corner at the back of the book; X: its thickness, Y: away from the shelf's front, Z: up."""
    place = lambda x, y, z: at + X * x + Y * y + Z * z; r = min(w * .42, 2.6); t = np.linspace(np.pi, 0, 9); u0, u1, v0, v1 = back; c0, c1, d0, d1 = COVER[u0]
    bands = (.14, .32, .68, .86); zs = [0, .012]; off = [-.35, 0]
    for b in bands: zs += [b - .022, b - .010, b + .010, b + .022]; off += [0, .42, .42, 0]
    zs += [.988, 1]; off += [0, -.35]
    def ring(z, o):
        side = [(0, deep), (0, deep * .5), (0, r)]; arc = [(w / 2 - w / 2 * np.cos(np.pi - k), r - np.sin(k) * (r + o)) for k in t]; return [place(x, y, z * h) for x, y in side + [(w / 2 + w / 2 * np.cos(k), r - np.sin(k) * (r + o)) for k in t] + [(w, r), (w, deep * .5), (w, deep)]]
    P = [ring(z, o) for z, o in zip(zs, off)]; us = np.r_[[c1, (c0 + c1) / 2, c0 + .01], u0 + (u1 - u0) * (.06 + .88 * np.linspace(0, 1, 9)), [c0 + .01, (c0 + c1) / 2, c1]]
    T = [[(u, (d1 - (d1 - d0) * z) if j < 3 or j > 11 else v1 - (v1 - v0) * z) for j, u in enumerate(us)] for z in zs]; mid = place(w / 2, deep * .5, h / 2); flat = np.array([(1, 1, 0)] * 3 + [(0, 1, 0)] * 9 + [(1, 1, 0)] * 3)
    for a, b in ((0, 3), (2, 13), (12, 15)): s.grid([p[a:b] for p in P], [q[a:b] for q in T], lambda i, j, p: (-X if a == 0 else X) if a != 2 else p - place(w / 2, r + .5, 0) - Z * ((p - place(0, 0, 0)) @ Z))
    for z, n in ((0, -Z), (h, Z)):                                                                                             # covers and back from above
        for x in (0, w - .7): s.grid([[place(x, r, z), place(x + .7, r, z)], [place(x, deep, z), place(x + .7, deep, z)]], [[(c0, d0), (c0 + .02, d0)], [(c0, d1), (c0 + .02, d1)]], lambda *_, n=n: n)
        arc = [place(w / 2 + w / 2 * np.cos(k), r - np.sin(k) * r * .87, z) for k in t]; s.grid([arc, [place(w / 2 + (w / 2 - .7) * np.cos(k), r, z) for k in t]], [[(c0 + .01, d0)] * 9, [(c0 + .03, d0 + .02)] * 9], lambda *_, n=n: n)
    lift = .9; x0, x1 = .55, w - .55; z0, z1 = lift, h - lift; y0, y1 = r * .55, deep - 1.1                                     # the pages
    for z, n in ((z0, -Z), (z1, Z)): s.grid([[place(x0, y0, z), place(x1, y0, z)], [place(x0, y1, z), place(x1, y1, z)]], [[(.02, .23), (.24, .23)], [(.02, .02), (.24, .02)]], lambda *_, n=n: n)
    s.grid([[place(x0, y1, z0), place(x1, y1, z0)], [place(x0, y1, z1), place(x1, y1, z1)]], [[(.02, .47), (.24, .47)], [(.02, .26), (.24, .26)]], lambda *_: Y)


def row(s, p, rg):
    """One of the old boxes: one blue book or three others."""
    front = p[p[:, 1] < p[:, 1].mean()]; low = front[np.argsort(front[:, 2])]; a, b = sorted(low[:2], key=lambda x: x[0]); top = sorted(low[2:], key=lambda x: x[0])[0]; X, Z = unit(b - a), unit(top - a); w, h = np.linalg.norm(b - a), np.linalg.norm(top - a); deep = np.ptp(p[:, 1]); Y = np.array([0, 1., 0])
    backs = BACKS['blue' if w < 12 else 'many']; cut = np.cumsum([0] + [q[1] - q[0] for q in backs]); cut = cut / cut[-1] * w
    for (x0, x1), q in zip(zip(cut, cut[1:]), backs): many = len(backs) > 1; d = rg.uniform(0, 2.2) if many else 0; book(s, a + X * (x0 + .12) + Y * (d + .2), X, Y, Z, x1 - x0 - .24, h * (rg.uniform(.9, 1.) if many else 1), deep - d - rg.uniform(.2, 2) * many - .4, q, rg)


def board(s, faces, r=.9):
    """A box of flat sides with its picture: every side a little smaller, and a worn strip between each two.  faces: [(points, uvs)] with 4 corners each."""
    N, small = [], {}
    c = np.mean([p for f in faces for p in f[0]], 0)
    for k, (p, t) in enumerate(faces):
        p, t = np.array(p), np.array(t); n = unit(np.cross(p[1] - p[0], p[2] - p[0])); n = n if n @ (p.mean(0) - c) > 0 else -n; N.append(n); new = []
        for i in range(4):
            e, f = p[(i + 1) % 4] - p[i], p[i - 1] - p[i]; a, b = r / np.linalg.norm(e), r / np.linalg.norm(f); new.append((p[i] + e * a + f * b, t[i] + (t[(i + 1) % 4] - t[i]) * a + (t[i - 1] - t[i]) * b)); small[k, tuple(np.round(p[i], 1))] = new[-1]
        ids = [s.point(x, n, y) for x, y in new]; s.face(ids[0], ids[1], ids[2]); s.face(ids[0], ids[2], ids[3])
    edges = {}
    for k, (p, t) in enumerate(faces):
        for i in range(4): a, b = (tuple(np.round(p[j % 4], 1)) for j in (i, i + 1)); edges.setdefault(frozenset((a, b)), []).append((k, a, b))
    corner = {}
    for e in edges.values():
        if len(e) < 2: continue
        (k, a, b), (l, *_) = e[:2]; ids = [s.point(small[f, x][0], N[f], small[k, x][1]) for f, x in ((k, a), (k, b), (l, b), (l, a))]; s.face(ids[0], ids[1], ids[2]); s.face(ids[0], ids[2], ids[3]); [corner.setdefault(x, set()).update((k, l)) for x in (a, b)]
    for x, of in corner.items():
        if len(of) == 3: of = sorted(of); s.face(*(s.point(small[k, x][0], N[k], small[of[0], x][1]) for k in of))


MOULD = [(0, -.1, .0), (.02, -2.6, .012), (.07, -4.6, .022), (.15, -5.9, .03), (.24, -5.9, .037), (.30, -4.7, .042), (.34, -4.7, .046), (.38, -6.4, .05), (.46, -7.9, .058), (.57, -8.3, .068), (.68, -7.6, .08), (.77, -5.6, .09), (.80, -4.2, .097), (.84, -4.6, .10), (.90, -4.5, .108), (.95, -3.6, .116), (1, -2.1, .124)]


def frame(m, B):
    q = m.meshes[1]; s = Skin(q, B[0]); out = np.array([(-81.5, 88.), (87.5, 88.), (87.5, 186.1), (-81.5, 186.1)]); inn = np.array([(-67.7, 97.9), (73.6, 97.9), (73.6, 176.2), (-67.7, 176.2)])
    for i in range(4):
        j = (i + 1) % 4; span = (.0, 1.) if i % 2 == 0 else (.21, .79); rows, tex = [], []
        for d, y, v in MOULD: a, b = (out[k] + (inn[k] - out[k]) * d for k in (i, j)); w = np.linspace(0, 1, 5)[:, None]; rows.append([(x, y, z) for x, z in a + (b - a) * w]); tex.append([(span[0] + (span[1] - span[0]) * (d * .08 + t * (1 - d * .16)), v + .004) for t in np.linspace(0, 1, 5)])
        mid = (out[i] + out[j] + inn[i] + inn[j]) / 4; s.grid(rows, tex, lambda _, k, p: p - np.array([p[0] if i % 2 == 0 else mid[0], -1.5, mid[1] if i % 2 == 0 else p[2]]))


def make(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object96.bmd')); B = [np.array(b) for b in detail.pose(m)]; rg = np.random.default_rng(96)
    for q in m.meshes:
        name = q.file.lower()
        if not name.startswith('book'): continue
        P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); UV = list(q.t); parts = pieces(q, P); bone = q.v[0][0]; s = Skin(q, B[bone], bone)
        for g in parts:
            if name.startswith('books.'): row(s, P[sorted({k for x in g for k in x[0][:3]})], rg); continue
            quads = []
            for a, b in zip(g[::2], g[1::2]): p = [(P[k], UV[c][:2]) for k, c in zip(a[0][:3], a[2][:3])]; d = [(P[k], UV[c][:2]) for k, c in zip(b[0][:3], b[2][:3])]; last = next(x for x in d if min(np.linalg.norm(x[0] - y[0]) for y in p) > .5); i = next(i for i in range(3) if min(np.linalg.norm(p[i][0] - y[0]) for y in d) > .5); p = p[i:] + p[:i]; o = [p[0], p[1], last, p[2]]; quads.append(([x[0] for x in o], [x[1] for x in o]))
            board(s, quads)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); art = bmd.load(find(os.path.join(content, PLACE), 'Object98.bmd')); frame(art, [np.array(b) for b in detail.pose(art)])
    for name, m in (('Object96', make(content)), ('Object98', art)): bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
