"""kugis.py <Content> <out Content>: the ship of the login screen (map/00-Lorencia/objects/Ship01).

The ship was a box with boards, ropes and carvings painted on it.  Now every board of the hull and of the deck is a board with worn edges,
the railing has beams and iron bands, the dragon and the ornaments are cut as deep as their picture is light and dark, the mast and the yards are round,
the shields are bent, the sail is rolled up in folds with ropes round it, and the rigging is laid rope with iron rings.
Sizes, places, bones and pictures stay.
"""
import copy, os, sys
import numpy as np
from shapely.geometry import box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, muri, virves
from apali import pieces
from celms import Skin
from devmajas import prism, soften, tiles
from laudis import space, sub
from ozols import find
from pilsmuri import carved
from smede import add
PLACE = os.path.join('map', '00-Lorencia', 'objects')
unit = detail.unit
# the boards in the pictures: from u, from v, to u, to v
HULL = [b for i, (v0, v1) in enumerate(zip((0, .157, .327, .4945, .6625, .826), (.155, .324, .4915, .6595, .823, .998))) for b in ([(.002, v0, .484, v1), (.492, v0, .998, v1)] if i % 2 == 0 else [(.002, v0, .996, v1)])]
DECK = [b for i, (u0, u1) in enumerate(zip((.002, .167, .333, .500, .666, .835), (.160, .327, .494, .660, .829, .997))) for b in ([(u0, .002, u1, .486), (u0, .496, u1, .996)] if i % 2 == 0 else [(u0, .012, u1, .992)])]
RAIL = [((0, .004, 1, .112), 3.6), ((0, .125, 1, .325), 5.0), ((.002, .335, .088, .865), 3.4), ((0, .885, 1, .996), 3.6)]


def boards(m, B, name, cells, high, less, smallest=10, water=-1e9):
    n = 0
    for number, g in enumerate(jumts.groups(m, B, name)):
        if min(muri.wide(g)) < smallest: continue
        r = jumts.Roof(g['q'], B); soften(g, B)
        for i, j in tiles(g):
            for k, c in enumerate(cells):
                if (np.array([i + .5, j + .5, 1]) @ g['M'])[2] < water: continue                       # nobody sees it under the water
                c, h = c if isinstance(c[0], tuple) else (c, np.random.default_rng((i + 50) * 7919 + (j + 50) * 104729 + k + number * 17).uniform(*high)); done = prism(r, g, box(i + c[0], j + c[1], i + c[2], j + c[3]), h, less, flat=.6, plain=True); n += done
    return n


def spar(q, B, ids, uv, sides=12):
    """A long piece becomes round: rings along its axis, with the place of the picture along it as before."""
    P = space(q, B)[ids]; c = P.mean(0); d = unit(np.linalg.svd(P - c)[2][0]); s = (P - c) @ d; order = np.argsort(s); rings = [[order[0]]]
    for i in order[1:]:
        if s[i] - s[rings[-1][0]] > max(6, np.ptp(s) * .02): rings.append([])
        rings[-1].append(i)
    rings = [r for r in rings if len(r) > 2]
    if len(rings) < 2: return None
    C = np.array([P[r].mean(0) for r in rings]); first = P[rings[0]] - C[0]; R = np.array([np.linalg.norm((P[r] - k) - ((P[r] - k) @ d)[:, None] * d, axis=1).mean() * .97 for r, k in zip(rings, C)]); U = np.array([uv[ids[i]] for i in range(len(ids))]); fit = np.polyfit(s, U[:, 1], 1) if np.ptp(U[:, 1]) > np.ptp(U[:, 0]) else None; lo, hi = (U[:, 0].min(), U[:, 0].max()) if fit is not None else (U[:, 1].min(), U[:, 1].max()); fit2 = fit if fit is not None else np.polyfit(s, U[:, 0], 1)
    t = np.linspace(0, len(C) - 1, max(len(C), int(np.ptp(s) / 45) + 2)); K = np.array([[np.interp(x, range(len(C)), C[:, k]) for k in range(3)] for x in t]); W = np.interp(t, range(len(C)), R); x = unit(np.cross(d, (.3, .9, .2))); y = np.cross(d, x); a = np.arange(sides + 1) / sides * 2 * np.pi; rows, tex = [], []
    for k, (p, w) in enumerate(zip(K, W)): along = np.polyval(fit2, (p - c) @ d); around = lo + (hi - lo) * abs(1 - a / np.pi); rows.append(p + w * (1 + .02 * np.sin(k * 2.1)) * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y)); tex.append(np.c_[around, np.full(sides + 1, along)] if fit is not None else np.c_[np.full(sides + 1, along), around])
    rows = [[K[0]] * (sides + 1)] + rows + [[K[-1]] * (sides + 1)]; tex = [tex[0]] + tex + [tex[-1]]; K = np.r_[K[:1] + 1e-3, K, K[-1:]]; o = copy.copy(q); z = Skin(o, B[q.v[ids[0]][0]], q.v[ids[0]][0]); z.grid(rows, tex, lambda i, j, p: p - K[i] if 0 < i < len(K) - 1 else (-d if (i == 0) == ((C[-1] - C[0]) @ d > 0) else d)); return o


def round_spars(q, B):
    P = space(q, B); new, gone = [], set()
    for g in pieces(q, P):
        ids = sorted({i for f in g for i in f[0]}); size = np.sort(np.ptp(P[ids], axis=0)); c = P[ids] - P[ids].mean(0); s = np.linalg.svd(c, full_matrices=False)[1] / len(ids) ** .5
        if s[0] > 5 * s[1] and s[1] < 22: o = spar(q, B, ids, {i: q.t[t][:2] for f in g for i, t in zip(f[0], f[2])}); o and (new.append(o), gone.update(id(f) for f in g))
    k = sub(q, [f for f in q.f if id(f) not in gone]); q.v, q.n, q.t, q.f = k.v, k.n, k.t, k.f; return new


def ends(q, P, g):
    """The middle, the half width and the picture of a strip at both of its ends."""
    uv = {i: np.array(q.t[t][:2]) for f in g for i, t in zip(f[0], f[2])}; lo, hi = ([i for i in uv if (uv[i][1] > .5) == s] for s in (False, True)) if min(v[1] for v in uv.values()) < .5 else ([], []); return [(P[k].mean(0), np.ptp(P[k], axis=0), np.mean([uv[i][1] for i in k])) for k in (lo, hi)], uv


def rigging(q, B):
    """Every strip becomes a laid rope that hangs a little."""
    P = space(q, B); G = pieces(q, P); new = []
    for g in G:
        (a, w, v0), (b, _, v1) = ends(q, P, g)[0]; long = np.linalg.norm(b - a); r = max(np.linalg.norm(w) * .42, 1.6); t = np.linspace(0, 1, 14); flat = np.linalg.norm((b - a)[:2]) / long; line = a + (b - a) * t[:, None] - np.array([0, 0, 1]) * (4 * t * (1 - t))[:, None] * long * .022 * flat; o = copy.copy(q); s = Skin(o, B[q.v[g[0][0][0]][0]], q.v[g[0][0][0]][0]); virves.rope(s, line, r, r * 7, 6, max(long / 26, 9.), lambda x: 0); far = np.linalg.norm(np.diff(line, axis=0), axis=1).sum(); k = 7
        o.t = [(.36 + .20 * ((i % k) / k), float(v0 + (v1 - v0) * (i // k) / (len(o.t) // k))) for i in range(len(o.t))]; new.append(o)
    q.v, q.n, q.t, q.f = [], [], [], []; [add(q, o) for o in new]; return len(new)


def shackles(q, B):
    """The iron eyes that hold the ropes: two straps and a ring at both ends."""
    P = space(q, B); new = []
    for g in pieces(q, P):
        uv = {i: np.array(q.t[t][:2]) for f in g for i, t in zip(f[0], f[2])}; ids = list(uv); K = np.c_[[uv[i] for i in ids], np.ones(len(ids))]; M = np.linalg.lstsq(K, P[ids], rcond=None)[0]; at = lambda u, v: np.array([u, v, 1]) @ M; wide = np.linalg.norm(M[0]); bone = q.v[ids[0]][0]
        c = [(.10, .80), (.10, .20), (.22, .07), (.5, .045), (.78, .07), (.90, .20), (.90, .80), (.78, .93), (.5, .955), (.22, .93), (.10, .80)]; line = np.array([at(*p) for p in c]); d = np.gradient(line, axis=0); n = unit(np.cross(M[0], M[1])); r = wide * .085; a = np.arange(7) / 6 * 2 * np.pi; rows, tex = [], []
        for (u, v), p, e in zip(c, line, d): e = unit(e); x = np.cross(e, n); rows.append([p + r * (np.cos(b) * x + np.sin(b) * n) for b in a]); tex.append([(.06 + .05 * np.cos(b) if .15 < v < .85 else .45 + .08 * np.cos(b), .5 if .15 < v < .85 else (.07 if v < .5 else .9)) for b in a])
        o = copy.copy(q); s = Skin(o, B[bone], bone); s.grid(rows, tex, lambda i, j, p: p - line[i]); new.append(o)
    q.v, q.n, q.t, q.f = [], [], [], []; [add(q, o) for o in new]; return len(new)


def sail(q, B, cord):
    """The sail is rolled up on its yard: folds run along it, and every few steps a rope is tied round."""
    P = space(q, B); bones = np.array([v[0] for v in q.v]); X = P[:, 0]; order = np.argsort(X); rings = [[order[0]]]
    for i in order[1:]:
        if X[i] - X[rings[-1][0]] > 15: rings.append([])
        rings[-1].append(i)
    rings = [r for r in rings if len(r) > 2]; x = np.array([X[r].mean() for r in rings]); lo, hi = (np.array([f(P[r][:, 1:], axis=0) for r in rings]) for f in (np.min, np.max)); bone = [int(np.bincount(bones[r]).argmax()) for r in rings]; T = {}
    for f in q.f:
        for i, t in zip(f[0], f[2]): T.setdefault(i, []).append(q.t[t][:2])
    u = np.polyfit([X[i] for i in T], [np.mean([t[0] for t in T[i]]) for i in T], 1); n, sides = 110, 18; S = np.linspace(x[0], x[-1], n); a = np.arange(sides + 1) / sides * 2 * np.pi; tie = np.linspace(x[0] + 45, x[-1] - 45, 10); rg = np.random.default_rng(4); w = rg.uniform(0, 6, 6); o = copy.copy(q); o.v, o.n, o.t, o.f = [], [], [], []; rows = np.zeros((n, sides + 1, 3)); mid = np.zeros((n, 3))
    for i, s in enumerate(S):
        y0, z0, y1, z1 = (np.interp(s, x, k) for k in (lo[:, 0], lo[:, 1], hi[:, 0], hi[:, 1])); pinch = 1 - .20 * np.exp(-(np.abs(tie - s).min() / 9) ** 2) + .07 * (1 - np.exp(-(np.abs(tie - s).min() / 26) ** 2)); k = a + .5 * np.sin(s / 90 + w[0]); R = pinch * (1 + .075 * np.sin(3 * k + w[1] + s / 120) + .055 * np.sin(7 * k + w[2] - s / 60) + .035 * np.sin(11 * k + w[3] + s / 35)); R[-1] = R[0]; mid[i] = s, (y0 + y1) / 2, (z0 + z1) / 2; rows[i] = np.c_[np.full(sides + 1, s), mid[i][1] + np.cos(a) * (y1 - y0) / 2 * R, mid[i][2] + np.sin(a) * (z1 - z0) / 2 * R]
    N = np.cross(np.gradient(rows, axis=1), np.gradient(rows, axis=0)); N[:, 0] = N[:, -1] = N[:, 0] + N[:, -1]; N *= np.sign((N * (rows - mid[:, None])).sum())
    for i, s in enumerate(S):
        b = bone[int(np.argmin(abs(x - s)))]; R_, c = B[b][:3, :3], B[b][:3, 3]
        for j in range(sides + 1): o.v.append((b, 0, *(R_.T @ (rows[i, j] - c)))); o.n.append((b, 0, *(R_.T @ unit(N[i, j])), 0, 0)); o.t.append((float(np.polyval(u, s)), float(.03 + .94 * abs(1 - ((a[j] + np.pi * 1.5) % (2 * np.pi)) / np.pi))))
    W = sides + 1
    for i in range(n - 1):
        for j in range(sides):
            for f in ((i * W + j, i * W + j + 1, i * W + W + j + 1), (i * W + j, i * W + W + j + 1, i * W + W + j)):
                z = rows.reshape(-1, 3)[list(f)]; o.f.append(((f if np.cross(z[1] - z[0], z[2] - z[0]) @ N.reshape(-1, 3)[f[0]] > 0 else f[::-1]),) * 3 + (b'',))
    q.v, q.n, q.t, q.f = o.v, o.n, o.t, o.f
    for s in tie:
        i = int(np.argmin(abs(S - s))); b = bone[int(np.argmin(abs(x - s)))]
        for shift in (-2.6, 2.6):
            line = mid[i] + (rows[i] - mid[i]) * 1.04 + (shift, 0, 0); k = copy.copy(cord); z = Skin(k, B[b], b); virves.rope(z, line, 2.3, 15, 5, 8., lambda x: 0); k.t = [(.36 + .20 * ((t % 6) / 6), float(t // 6) * .35) for t in range(len(k.t))]; add(cord, k)
    return len(tie)


def weld(q):
    """Equal points, normals and places in the picture are kept once: the file is a third of the size."""
    for name, digits in (('v', 2), ('n', 2), ('t', 4)):
        old = getattr(q, name); seen, new, to = {}, [], []
        for a in old:
            k = (a[0], *np.round(a[2:5], digits)) if name != 't' else tuple(np.round(a[:2], digits))
            if k not in seen: seen[k] = len(new); new.append(a)
            to.append(seen[k])
        setattr(q, name, new); j = 'vnt'.index(name); q.f = [(*f[:j], tuple(to[i] for i in f[j][:3]), *f[j + 1:]) for f in q.f]
    q.f = [f for f in q.f if len(set(f[0][:3])) == 3]


def skin(im, wide): L = im @ (.299, .587, .114); return np.clip(.45 + .5 * (wide(L, .9) - wide(L, 6.)) / 22 + .25 * (wide(L, 3.) - wide(L, 14.)) / 16, 0, 1.1)


def make(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Ship01.bmd')); B = [np.array(b) for b in detail.pose(m)]; part = {q.file.lower(): q for q in m.meshes}; done = {}
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    wood = part['tileground03.jpg']; spars = round_spars(wood, B); done['spars'] = len(spars)
    done['deck'] = boards(m, B, 'tileground03', DECK, (1.0, 3.4), 1.2, smallest=16, water=60); [add(wood, o) for o in spars]
    done['hull'] = boards(m, B, 'ship01', HULL, (2.4, 5.6), 1.5); done['rail'] = boards(m, B, 'ship03', RAIL, None, 1.2)
    done['carved'] = carved(content, part['ship04.jpg'], B, 7., 5, 17., skin, .3, PLACE, .8, 2.2), carved(content, part['ship07.jpg'], B, 6., 5, 14., skin, .3, PLACE, .6, 1.9)
    cord = part['ship06.tga']; done['ropes'] = rigging(cord, B); done['rings'] = shackles(part['ship07.tga'], B); done['ties'] = sail(part['ship05.jpg'], B, cord); [weld(q) for q in m.meshes]; print(done); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); m = make(content); bmd.save(m, os.path.join(folder, 'Ship01.bmd')); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
