"""sikumi.py <Content> <out Content>: small plants of Noria: fruit bulbs (Object04), the vine arch (Object20), the golden water flowers (Object27)
the climbing plants (Object01, Object35) and the broad leaves (Object05).

The bulbs were double pyramids with a paper collar: now they are round with ribs, and every dry fibre of the crown is a blade.  The arch keeps its
stem and gets the vine that its picture shows coiled round it, with tendrils and a few leaves.  The flowers have three rings of cupped petals and
heart-shaped leaves, and still swim on their own bones.  The climbing plants have round stems, stalks and arched leaves.
New picture: ownnoriagold.ozt with a petal, a leaf, a dry fibre and the bark of the vine.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find
from apali import pieces
from celms import Skin
from karogs import blur, through
from paparde import curve
PLACE = os.path.join('map', '03-Noria', 'objects')
OWN = 'ownnoriagold.tga'
unit = detail.unit
rg = np.random.default_rng(27)


def step(x, a, b): k = np.clip((x - a) / (b - a), 0, 1); return k * k * (3 - 2 * k)


def picture(folder):
    S = 128; t, s = np.mgrid[:S, :S]; t, s = (t + .5) / S, (s + .5) / S * 2 - 1; out = np.full((2 * S, 2 * S, 4), 255.); f5, f2 = (np.asarray(mufiles.read(find(folder, n)).convert('RGBA'), float) for n in ('flower05.OZT', 'flower02.OZT')); grain = blur(rg.normal(0, 1, (S, S)), np.ones(3) / 3); grain /= grain.std()
    def rows(a, n=12):                                       # the colour from the foot to the tip, as in the old picture
        h = a.shape[0]; c = np.array([(lambda p: p[p[:, 3] > 200][:, :3].mean(0) if (p[:, 3] > 200).any() else [np.nan] * 3)(a[int(h * k / n):max(int(h * (k + 1) / n), int(h * k / n) + 1)].reshape(-1, 4)) for k in range(n)])[::-1]
        ok = ~np.isnan(c[:, 0]); return lambda v: np.stack([np.interp(v, (np.arange(n)[ok] + .5) / n, c[ok, k]) for k in range(3)], -1)
    line = lambda w, n, sharp: np.clip(np.cos(w * np.pi * 2 * n), 0, 1) ** sharp
    petal = rows(f5[:, 1:13])(t); veins = line(s * (1.1 - .35 * t) * .5, 7, 5); petal = petal * (1.06 - .17 * veins + .10 * np.cos(s * 2.6) - .18 * step(np.abs(s), .72, 1) - .25 * (1 - step(t, 0, .22)) + .03 * grain)[..., None]; out[:S, :S, :3] = petal
    leaf = rows(f5[8:, 15:31])(t); w = np.abs(s); side = np.clip(np.cos((t * 7 - w * 2.1) * 2 * np.pi), 0, 1) ** 8 * step(w, .06, .2); mid = np.exp(-(s / .05) ** 2); rim = step(w + .02 * grain, .84, .95) + step(t, .95, 1); leaf = leaf * (1.0 + .30 * np.cos((t * 7 - w * 2.1) * 2 * np.pi + 1.3) * step(w, .05, .3) * .5 + .05 * grain)[..., None]
    leaf = leaf * (1 - .35 * side)[..., None] + np.array([118, 142, 52.]) * (.55 * mid + .16 * side)[..., None]; rim = np.clip(rim, 0, 1)[..., None]; out[:S, S:, :3] = leaf * (1 - .55 * rim) + np.array([110, 142, 34.]) * .55 * rim
    dry = f2[34:][f2[34:, :, 3] > 200][:, :3]; order = dry[np.argsort(dry.sum(1))]; k = len(dry) // 4; d, l = order[:k].mean(0), order[-k:].mean(0); m = np.clip(.5 + .33 * np.cos(s * 9 + 2 * np.sin(t * 5)) + .16 * grain - .3 * step(np.abs(s), .6, 1), 0, 1)[..., None]; out[S:, :S, :3] = (d + (l - d) * m) * (1.12 - .25 * t)[..., None]
    c = np.clip(.5 + .5 * np.cos(s * np.pi), 0, 1)[..., None]; out[S:, S:, :3] = np.array([40, 46, 10.]) * (1 - c) + np.array([214, 200, 40.]) * c * (1 + .08 * grain * np.cos(t * 30))[..., None]
    return np.clip(out, 0, 255)


def at(q, B): return np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v])


def on(s, B, bone): s.bone, s.R, s.o = bone, B[bone][:3, :3], B[bone][:3, 3]


def sheet(s, P, N, cell):
    """Rows of points from foot to tip with their normals; cell = the quarter of our picture."""
    P = np.asarray(P, float); a, b = P.shape[:2]; k = [[s.point(P[i, j], N[i][j], (cell[0] + .012 + .476 * j / (b - 1), cell[1] + .012 + .476 * i / (a - 1))) for j in range(b)] for i in range(a)]
    for i in range(a - 1):
        for j in range(b - 1): s.face(k[i][j], k[i][j + 1], k[i + 1][j + 1]); s.face(k[i][j], k[i + 1][j + 1], k[i + 1][j])


def heart(s, foot, way, L, W, rise, droop, up=np.array([0, 0, 1.]), rows=6):
    """A heart-shaped leaf: way = where it points."""
    way = unit(np.asarray(way, float)); side = unit(np.cross(up, way)); up = np.cross(way, side); P, N = [], []
    for t in np.linspace(0, 1, rows + 1):
        w = W * max(np.sin(np.pi * (.05 + .84 * t) ** .85), 0) ** .55; r, n = [], []
        for k in (-1, -.5, 0, .5, 1):
            back = -.13 * L * step(t, .6, 1) * (1 - abs(k)) ** 1.5 * (t > .9); p = foot + way * (t * L + back) + side * w * k + up * (rise * np.sin(t * 1.9) - droop * t * t + W * .16 * abs(k) ** 1.4 * (1 - .8 * t)); r.append(p); n.append(unit(up - side * k * .38 + way * (.35 * t - .2) + [0, 0, .3]))
        P.append(r); N.append(n)
    sheet(s, P, N, (.5, 0))


def bulbs(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object04.bmd')); B = [np.array(b) for b in detail.pose(m)]; fruit, crown = m.meshes; P = at(fruit, B); all_ = []
    for f in list(pieces(fruit, P)):
        uv = {v: fruit.t[t] for g in f for v, t in zip(g[0], g[2])}; low = next(P[v] for v in uv if uv[v][1] > .99); high = next(P[v] for v in uv if uv[v][1] < .69); ring = [v for v in uv if .70 < uv[v][1] < .97]; c = P[ring].mean(0); r = np.mean([np.linalg.norm(np.cross(P[v] - low, unit(high - low))) for v in ring]); all_.append((low, high, r, fruit.v[ring[0]][0]))
    s, d = Skin(fruit, B[0]), Skin(crown, B[0]); crown.file = OWN; A = np.linspace(0, 2 * np.pi, 19)
    for low, high, r, bone in all_:
        on(s, B, bone); on(d, B, bone); axis = high - low; L = np.linalg.norm(axis); z = axis / L; x = unit(np.cross(z, (0, 1, .1))); y = np.cross(z, x); turn = rg.uniform(0, 6.28); rows, tex = [], []
        for h, w in ((0, .02), (.03, .34), (.10, .68), (.22, .97), (.36, 1.10), (.50, 1.12), (.64, 1.02), (.76, .84), (.86, .62), (.94, .50), (1.0, .40)):
            g = r * w * (1 + .075 * np.cos(2 * np.pi * (A / (2 * np.pi) - .5) / .4) * min(w, 1)); rows.append(low + axis * h + np.outer(np.cos(A + turn) * g, x) + np.outer(np.sin(A + turn) * g, y)); tex.append([(a / (2 * np.pi), .992 - .315 * h) for a in A])
        s.grid(rows, tex, lambda i, j, p: p - (low + axis * .45))
        for n, n_ in enumerate((13, 11)):                    # the dry crown
            for i in range(n_):
                a = (i + rg.uniform(-.3, .3)) / n_ * 2 * np.pi; o = np.cos(a) * x + np.sin(a) * y; side = np.cross(z, o); long = L * rg.uniform(.50, .82) * (1 - .18 * n); flare = r * rg.uniform(.9, 1.6) * (1 - .45 * n); wide = r * rg.uniform(.10, .16); P_, N_ = [], []; sway = rg.normal(0, .22)
                for t in np.linspace(0, 1, 5):
                    c = low + axis * .84 + o * (r * .52 + flare * t ** 1.7) + z * long * (t - .28 * t ** 2.2) + side * long * sway * t * t; w = wide * (1 - t ** 1.6) + .05; P_.append([c - side * w, c + side * w]); N_.append([unit(o * .8 + z * .5 - side * .4 + [0, 0, .3]), unit(o * .8 + z * .5 + side * .4 + [0, 0, .3])])
                sheet(d, P_, N_, (0, .5))
    return m


def arch(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object20.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; half = [(58, -2, 4.0), (61, 44, 4.2), (79, 85, 4.2), (80, 133, 5.8), (66, 203, 5.6), (45, 221, 8.0)]; C = np.array([(-x, -5, z) for x, z, _ in half] + [(0, -5, 236)] + [(x, -5, z) for x, z, _ in half[::-1]], float); R = np.array([r for *_, r in half] + [13.2] + [r for *_, r in half[::-1]])      # the middle of the stem and its thickness in the plane of the arch
    detail.refine(m); fine = np.linspace(0, len(C) - 1.001, 260); line = np.array([through(C, t) for t in fine]); rad = np.interp(fine, range(len(R)), R); go = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; total = go[-1]; S = np.arange(4, total - 4, 1.0); near = lambda s: np.array([np.interp(s, go, line[:, k]) for k in range(3)])
    dense = np.array([1 / 62 + sum(np.exp(-((s - total * c) / 15) ** 2) for c in (.12, .30, .47, .66, .86)) * (1 / 11) for s in S]); turn = np.cumsum(dense) * 2 * np.pi; own = bmd.Record(); own.__dict__.update(q.__dict__); own.file = OWN; sk = Skin(own, B[0]); pts, way = [], []; last = -9.
    for s, a in zip(S, turn):
        if a - last < .62: continue
        last = a; c = near(s); d = unit(near(s + 3) - near(s - 3)); x = unit(np.cross(d, (0, 1, 0))); y = np.cross(d, x); r = np.interp(s, go, rad) + .6; o = np.cos(a) * x * r + np.sin(a) * y * 10.0; pts.append(c + o); way.append(unit(o))
    k = len(pts); sk.limb(pts, 1.25 + .25 * np.sin(np.arange(k) * .7), 5, (.52, .98), (.52, .98), uneven=.06)
    for i in range(9, k - 6, max(k // 11, 1)):               # tendrils and leaves, by turns
        p, o = pts[i], unit(way[i] + [0, 0, .25]); d = unit(pts[i + 1] - pts[i - 1])
        if (i // max(k // 11, 1)) % 2: w = np.linspace(0, 1, 15); size = rg.uniform(3.5, 5.5); sk.limb([p + o * (4 + 12 * min(t * 1.6, 1)) * min(t * 4, 1) + (d * np.cos(t * 11) + o * np.sin(t * 11)) * size * (1 - .8 * t) * min(t * 3, 1) for t in w], np.linspace(.8, .35, 15), 4, (.55, .95), (.55, .95))
        else: heart(sk, p, o + d * rg.uniform(-.5, .5) + [0, 0, .1], rg.uniform(15, 21), rg.uniform(6, 8), 3, 8, rows=5)
    k = len(q.v), len(q.n), len(q.t); q.v += own.v; q.n += own.n; q.t += own.t; q.f += [(*(tuple(i + o for i in f[j][:3]) for j, o in enumerate(k)), b'') for f in own.f]; return m      # the arch is light: the game adds its first picture to what is behind


def lilies(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object27.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = at(q, B); groups = {}
    for f in pieces(q, P): ids = sorted({i for g in f for i in g[0]}); groups.setdefault(q.v[ids[0]][0], [[], []])[int(max(q.t[t][0] for g in f for t in g[2]) > .5)].append(P[ids])
    s = Skin(q, B[0]); q.file = OWN
    for bone, (petals, pads) in groups.items():
        on(s, B, bone); all_ = np.concatenate(petals); c = np.array([*((all_.min(0) + all_.max(0)) / 2)[:2], 0]); z0, z1 = all_[:, 2].min(), all_[:, 2].max(); k = (z1 - z0) / 41.; turn = rg.uniform(0, 6)
        for n, r0, bend, high, wide in ((6, 20.5, 1.72, 36, 11.5), (6, 15.5, 2.05, 41, 9.8), (5, 9.5, 2.45, 39, 7.5)):
            turn += np.pi / n + .1
            for i in range(n):
                a0 = turn + i / n * 2 * np.pi + rg.normal(0, .06); P_, N_ = [], []; g = rg.uniform(.93, 1.06)
                for t in np.linspace(0, 1, 6):
                    r = k * (r0 * np.sin(.22 + bend * t) + (4.5 * max(t - .72, 0) / .28 if n == 6 and r0 > 18 else 0)); z = z0 - 5 * k + k * high * g * t ** .92 * 1.08; w = k * wide * np.sin(np.pi * np.clip(.10 + .90 * t, 0, 1) ** .82) ** .75 if t < 1 else .3; row, nn = [], []
                    for j in (-1, 0, 1): a = a0 + j * w / max(r, 7 * k); o = np.array([np.cos(a), np.sin(a), 0]); row.append(c + o * (r - k * .9 * (1 - abs(j)) * 0 + k * .8 * abs(j)) + [0, 0, z - k * 1.2 * abs(j) * t]); nn.append(unit(o * .8 + [0, 0, .75 - .5 * t]))
                    P_.append(row); N_.append(nn)
                sheet(s, P_, N_, (0, 0))
        for i, p in enumerate(pads): o = p.mean(0) - c; o[2] = 0; far = np.linalg.norm((p - c)[:, :2] @ unit(o)[:2, None], axis=1).max(); rise = p[:, 2].max() - p[:, 2].min(); heart(s, c + unit(o) * 3 * k + [0, 0, p[:, 2].min() + 1.5 + .7 * (i % 2)], unit(o), far - 3 * k, far * .46, rise * .75, rise * .55)
    return m


def tube(s, B, line, radius, bones, sides, u, v):
    """A round stalk whose rows hang on different bones, as the old one did."""
    line = np.asarray(line, float); along = np.gradient(line, axis=0); A = np.arange(sides + 1) / sides * 2 * np.pi; side = np.array([1., 0, 0]); ids = []
    for i, c in enumerate(line):
        d = unit(along[i]); side = unit(side - d * (side @ d)); o = np.cos(A)[:, None] * side + np.sin(A)[:, None] * np.cross(d, side); on(s, B, bones[i]); ids.append([s.point(c + o[k] * radius[i], o[k] + [0, 0, .15], (u[0] + (u[1] - u[0]) * abs(1 - 2 * k / sides), v[0] + (v[1] - v[0]) * i / (len(line) - 1))) for k in range(sides + 1)])
    P = lambda k: B[s.q.v[k][0]][:3] @ [*s.q.v[k][2:5], 1]; N = lambda k: B[s.q.n[k][0]][:3, :3] @ s.q.n[k][2:5]
    for i in range(len(line) - 1):
        for k in range(sides):
            for t in ((ids[i][k], ids[i][k + 1], ids[i + 1][k + 1]), (ids[i][k], ids[i + 1][k + 1], ids[i + 1][k])): x, y, z = map(P, t); s.q.f.append((t if np.cross(y - x, z - x) @ (N(t[0]) + N(t[1]) + N(t[2])) > 0 else t[::-1],) * 3 + (b'',))


def climber(content, name):
    """Stalks with heart-shaped leaves: Object01 has six stalks and ten leaves, Object35 one and five."""
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; stem, leaf = m.meshes; P, W = at(leaf, B), at(stem, B); cards, stalks = [], []
    for f in pieces(stem, W):
        uv = {v: stem.t[t][1] for g in f for v, t in zip(g[0], g[2])}; levels = [[v for v in uv if lo < uv[v] < hi] for lo, hi in ((.3, .4), (.1, .3), (-.1, .1))]; stalks.append(([W[k].mean(0) for k in levels], [stem.v[k[0]][0] for k in levels]))
    for f in pieces(leaf, P):
        uv = {v: leaf.t[t] for g in f for v, t in zip(g[0], g[2])}; rows = sorted(uv, key=lambda v: -uv[v][1]); rows = [sorted(rows[i:i + 3], key=lambda v: uv[v][0]) for i in (0, 3, 6)]; cards.append((P[rows], np.array([[uv[v] for v in r] for r in rows]), leaf.v[rows[0][1]][0]))
    s, w = Skin(stem, B[0]), Skin(leaf, B[0]); lines = []; quad_ = lambda t: np.array([(t - .5) * (t - 1) * 2, -4 * t * (t - 1), 2 * t * (t - .5)])
    for (a, b, c), (i, j, k) in stalks:
        t = np.array([0, .33, .66, 1, 1.35, 1.7, 2.]); bow = rg.normal(0, 2.2, (2, 3)) * [1, 1, 0]; line = np.array([(a + (b - a) * q + bow[0] * np.sin(np.pi * q) if q <= 1 else b + (c - b) * (q - 1) + bow[1] * np.sin(np.pi * (q - 1))) for q in t]); tube(s, B, line, [2.9, 2.5, 2.3, 2.1, 1.7, 1.2, .4], [i, i, j, j, j, k, k], 6, (.41, .53), (.34, .0)); lines.append((line, [i, i, j, j, j, k, k]))
    for G, U, bone in cards:
        on(w, B, bone); n0 = unit(np.cross(G[0, 2] - G[0, 0], G[2, 1] - G[0, 1])); n0 = n0 if n0[2] > 0 else -n0; R, Q = np.linspace(0, 1, 6), np.array([0, .25, .5, .75, 1]); P_ = np.array([[np.einsum('i,j,ijk', quad_(r), quad_(c), G) for c in Q] for r in R]); T = np.array([[np.einsum('i,j,ijk', quad_(r), quad_(c), U) for c in Q] for r in R]); wide = np.linalg.norm(G[1, 2] - G[1, 0])
        P_ += n0 * (wide * .15 * (np.abs(Q - .5) * 2)[None, :, None] - wide * .10 * R[:, None, None] ** 2 + wide * .05 * np.sin(R * 3)[:, None, None]); base = [[w.point(P_[i, j], unit(n0 + unit(P_[i, j] - P_[i, 2] + 1e-6) * -.4 + [0, 0, .35]), T[i, j]) for j in range(5)] for i in range(6)]
        for i in range(5):
            for j in range(4): w.face(base[i][j], base[i][j + 1], base[i + 1][j + 1]); w.face(base[i][j], base[i + 1][j + 1], base[i + 1][j])
        foot = P_[0, 2] - n0 * .6; best = min(((np.linalg.norm((p - foot) * [1, 1, .6]), k, p) for line, b_ in lines for k, p in zip(b_, np.array(line))), key=lambda q: q[0]); near = min((a + (b - a) * q for line, _ in lines for a, b in zip(line, line[1:]) for q in (0, .25, .5, .75)), key=lambda p: np.linalg.norm((p - foot) * [1, 1, .55])); tube(s, B, [near, near * .5 + foot * .5 + [0, 0, 2.0], foot, P_[2, 2] - n0 * .5], [1.3, 1.1, .9, .35], [bone] * 4, 4, (.42, .52), (.3, .05))
    return m


def tuft(content, name):
    """Object05: four tufts of three broad leaves; every leaf gets a fold, a round arch and a drooping tip, and young leaves stand in the middle."""
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = at(q, B); leaves = []
    for f in pieces(q, P):
        uv = {v: q.t[t] for g in f for v, t in zip(g[0], g[2])}; rows = sorted(uv, key=lambda v: (-round(uv[v][1], 2), uv[v][0])); G = P[rows].reshape(-1, 3, 3); leaves.append((G, np.array([uv[v] for v in rows]).reshape(-1, 3, 2), q.v[rows[0]][0]))
    s = Skin(q, B[0]); R, Q = np.linspace(0, 1, 9), np.array([0, .25, .5, .75, 1])
    def put(G, U, bone, n=9):
        on(s, B, bone); k = np.linspace(0, 1, len(G)); R = np.linspace(0, 1, n); L = np.linalg.norm(np.diff(G[:, 1], axis=0), axis=1).sum(); wide = np.linalg.norm(G[2, 2] - G[2, 0]); smooth = lambda A, t: curve(A, t * (len(A) - 1)); S = np.array([smooth(G, t) for t in R]); T = np.array([[np.interp(t, k, U[:, c, d]) for d in (0, 1)] for t in R for c in range(3)]).reshape(n, 3, 2)
        along = np.gradient(S[:, 1], axis=0); nn = np.array([unit(np.cross(S[i, 2] - S[i, 0], along[i])) for i in range(n)]); nn *= np.where(nn.mean(0)[2] < 0, -1, 1); ids = []
        for i in range(n):
            row = []
            for c in Q:
                a = (1 - c * 2, c * 2, 0) if c <= .5 else (0, 2 - c * 2, c * 2 - 1); p = np.dot(a, S[i]) + nn[i] * wide * (.13 * (abs(c - .5) * 2) ** 1.3 - .05 * np.sin(R[i] * 9 + c * 5) * abs(c - .5) * 2); side = unit(S[i, 2] - S[i, 0]); row.append(s.point(p, unit(nn[i] + side * (.5 - c) * .9 + [0, 0, .25]), np.dot(a, T[i])))
            ids.append(row)
        for i in range(n - 1):
            for j in range(4): s.face(ids[i][j], ids[i][j + 1], ids[i + 1][j + 1]); s.face(ids[i][j], ids[i + 1][j + 1], ids[i + 1][j])
    for G, U, bone in leaves: put(G, U, bone)
    feet = np.array([G[0, 1] for G, _, _ in leaves]); left = set(range(len(leaves)))
    while left:                                              # the young leaves: the old ones, smaller and turned between them
        i = min(left); near = [j for j in left if np.linalg.norm(feet[j] - feet[i]) < 42]; left -= set(near); c = feet[near].mean(0)
        for j in near:
            G, U, bone = leaves[j]; a = rg.uniform(.75, 1.35); M = np.array([[np.cos(a), -np.sin(a), 0], [np.sin(a), np.cos(a), 0], [0, 0, 1]]); H = (G - G[0, 1]) @ M.T * .86; h = H[:, :, :2].copy(); H[:, :, :2] = h * .62; H[:, :, 2] = H[:, :, 2] * .9 + np.linspace(0, 1, len(G))[:, None] ** .8 * np.linalg.norm(h[-1, 1]) * .78; put(H + c + (G[0, 1] - c) * .25 + [0, 0, 1.5], U, bone, 6)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name, make in (('Object01', climber), ('Object04', bulbs), ('Object05', tuft), ('Object20', arch), ('Object27', lilies), ('Object35', climber)):
        m = make(content, name) if make in (climber, tuft) else make(content); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
    mufiles.write(Image.fromarray(picture(os.path.join(content, PLACE)).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownnoriagold.ozt'))
