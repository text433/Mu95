#!/usr/bin/env python3
"""Bows and crossbows made round: loki.py <original Content> <out> [000 ...].

Limbs, shafts, strings and arrows are cut across again and again and get a round section and a smooth line
(sweep); every ring keeps the bone of the old ring next to it, so the bow bends as before. What has no such
line (carved middles, stocks) keeps its shape and gets the relief of its picture (muskuli.swell). The pictures
are drawn anew in the old layout (kalums.py). A piece whose picture other models borrow keeps that picture.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, apali, mufiles, kalums
from zobeni import Old, put, picture, relief, plain, thick, unit
from muskuli import swell
from smede import add
from laudis import sub

UP, LONG, WIDE = (0, 1, 2), (0, 2, 1), (1, 0, 2)        # (the side the picture is seen from, along, across): a bow stands along y, an arrow lies along z, a crossbow's limbs along x
BOW = {13: 'string', 10: 'arrow'}
TABLE = {
    '000': dict(kinds={32: 'limb', **BOW}, wound=(-17, 6), keep=(10,)), '001': dict(kinds={50: 'limb', **BOW}, tone=.89), '002': dict(kinds={56: 'limb', **BOW}), '003': dict(kinds={**BOW}, deep=.3, tone=.96),
    '004': dict(kinds={34: 'limb', **BOW}, keep=(13,), deep=.5, soft=1.4), '005': dict(kinds={34: 'limb', **BOW}, soft=1.4), '006': dict(kinds={56: 'limb', **BOW}, soft=1.4, deep=.3),
    '008': dict(kinds={**BOW}, string=WIDE, deep=.25, keep=(10,)), '009': dict(kinds={16: 'cross', **BOW}, string=WIDE, deep=.25), '010': dict(kinds={24: 'cross', 10: 'arrow', 13: 'string'}, string=WIDE, deep=.25),
    '011': dict(kinds={**BOW}, string=WIDE, deep=.3), '012': dict(kinds={**BOW}, string=WIDE, deep=.3, keep=(10,)),
}


def sweep(q, B, vb, V, X, T, way=UP, sides=12, step=2.2, soft=2.2, own=False, wound=None, least=.35):
    """Rings along the piece; `own`: only where the old ones are (a string is straight between its bones); wound: from, to with a winding."""
    way = list(way); back = np.argsort(way); X = X[:, :, way]; V = V[:, way]; n = unit(np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]) + 1e-12); lo, hi = X[:, :, 1].min(), X[:, :, 1].max()
    old = [Old(X[w], T[w]) if (w := n[:, 0] * s > .05).any() else None for s in (1, -1)]; old = [o or old[1 - i] or Old(X, T) for i, o in enumerate(old)]
    def cut(y):
        c = [a + (b - a) * (y - a[1]) / (b[1] - a[1]) for x in X for a, b in zip(x, np.roll(x, -1, 0)) if (a[1] - y) * (b[1] - y) <= 0 and abs(a[1] - b[1]) > 1e-6]
        return np.array(c)[:, [0, 2]] if len(c) > 2 else None
    fine = np.linspace(lo + .02, hi - .02, max(40, int((hi - lo) / .5))); k = [(y, *c.min(0), *c.max(0)) for y in fine if (c := cut(y)) is not None]; k = np.array(k); g = lambda v, s: v if s <= 0 else np.array([np.average(v, weights=np.exp(-((k[:, 0] - y) / min(s, max(.05, (y - lo) / 2.2), max(.05, (hi - y) / 2.2))) ** 2 / 2)) for y in k[:, 0]])
    k[:, 1:] = np.stack([g(k[:, i], 0 if own else soft) for i in range(1, 5)], 1); at = lambda y: np.array([np.interp(y, k[:, 0], k[:, i]) for i in range(1, 5)])
    ys = np.unique(V[:, 1].round(1)); ys = ys[np.r_[True, np.diff(ys) > .6]]; rows = ys if own else np.linspace(lo, hi, max(4, int((hi - lo) / step)) + 1)
    if wound: rows = np.unique(np.r_[rows[(rows < wound[0]) | (rows > wound[1])], np.arange(wound[0], wound[1], .62)])
    at_y = [set(vb[np.abs(V[:, 1] - y) < .7]) for y in ys]
    for y0, y1, b0, b1 in zip(ys, ys[1:], at_y, at_y[1:]):        # between two bones the old limb is one straight stretch: rings there would make it step when the bow bends
        if not b0 & b1 and not own: d = min(4., (y1 - y0) * .2); rows = np.r_[rows[(rows <= y0) | (rows >= y1)], y0, y0 + d, y1 - d, y1]
    rows = np.unique(np.r_[lo, lo + .15, rows[(rows > lo + .4) & (rows < hi - .4)], hi - .15, hi]); P, U, E, bone = [], [], [], []; a = np.arange(sides + 1) * 2 * np.pi / sides
    for j, y in enumerate(rows):
        x0, z0, x1, z1 = at(y); e = 0 if j in (0, len(rows) - 1) else 1; r = np.maximum([(x1 - x0) / 2, (z1 - z0) / 2], least if 1 < j < len(rows) - 2 else .05); m = (x0 + x1) / 2, (z0 + z1) / 2; w = 1 + (.07 * np.abs(np.sin(y * 1.25 + a / 2)) + .02 if wound and wound[0] <= y <= wound[1] else 0); c, s = np.cos(a), np.sin(a); c, s = np.sign(c) * np.abs(c) ** .85, np.sign(s) * np.abs(s) ** .85
        P += list(np.c_[m[0] + c * r[0] * w * e, np.full(len(a), y), m[1] + s * r[1] * w * e]); zz = m[1] + np.sin(a) * (z1 - z0) / 2 * .94; b = vb[np.abs(V[:, 1] - y).argmin()]; bone += [b] * len(a); inside = np.clip(y, lo + .1, hi - .1)
        for cc, z in zip(np.cos(a), zz): U.append(old[0 if cc >= 0 else 1](np.array([[inside, z]]))[0][0]); E.append((inside, z, cc))
    L = sides + 1; F = np.array([f for i in range(len(rows) - 1) for j in range(sides) for k_ in [i * L + j] for f in ((k_, k_ + L, k_ + L + 1), (k_, k_ + L + 1, k_ + 1))]); P = np.array(P); mid = P.reshape(-1, L, 3).mean(1)[F[:, 0] // L]; out = (P[F].mean(1) - mid)[:, [0, 2]]; g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])[:, [0, 2]]
    P = P[:, back]
    w = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])
    if ((P[F].mean(1) - mid[:, back]) * w).sum() < 0: F = F[:, ::-1]
    U, E = np.array(U)[F], np.array(E)[F]; near = E[:, :, 2].mean(1) >= 0
    for side, w in enumerate((near, ~near)):
        if w.any(): U[w] = old[side].seam(E[w][:, :, :2], U[w])
    put(q, B, np.array(bone), P, U, F, .5); y0, turn = (wound or (0, 0))
    def draw(Q):
        Q = Q[..., way]; f = kalums.rod(Q)
        return f if not wound else np.where((Q[..., 1] > wound[0]) & (Q[..., 1] < wound[1]), kalums.wrap(Q, Q[..., 1] * 1.25 + np.arcsin(np.clip((Q[..., 2] - Q[..., 2].mean()) / 3, -1, 1)) / 2), f)
    draw.crisp = 110; return draw


def make(content, out, k):
    src, folder = os.path.join(content, 'item/04-bows', k), os.path.join(out, 'item/04-bows', k); os.makedirs(folder, exist_ok=True); name = next(f for f in os.listdir(src) if f.lower().endswith('.bmd')); m = bmd.load(os.path.join(src, name)); B = [np.array(b) for b in detail.pose(m)]; w = {'keep': (), 'deep': 0, 'limit': 2.6, 'soft': 2.2, 'wound': None, 'string': UP, 'tone': 1, **TABLE[k]}; extra = []; tell = []
    for count, q in enumerate(m.meshes):
        if q.file.lower().endswith('.tga'): continue        # the feathers of the arrow
        im = picture(src, q.file.rsplit('.', 1)[0]) or (picture(os.path.join(os.path.dirname(src), '008'), 'crossbow05') if k == '012' else None); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); new, stay = (sub(q, []) for _ in range(2)); rest, paint = [], []
        for o in (new, stay): o.v, o.n, o.t, o.f = [], [], [], []
        for fs in apali.pieces(q, P):
            X, T = np.array([P[list(f[0][:3])] for f in fs]), np.array([[q.t[i][:2] for i in f[2][:3]] for f in fs]); i = sorted({a for f in fs for a in f[0]}); vb, V = np.array([q.v[a][0] for a in i]), P[i]; kind = w['kinds'].get(len(fs), 'rest'); to = stay if im is not None and len(fs) in w['keep'] else new; tell.append(f'{kind} {len(fs)}')
            if kind == 'limb': draw = sweep(to, B, vb, V, X, T, soft=w['soft'], wound=w['wound'], sides=14)
            elif kind == 'cross': draw = sweep(to, B, vb, V, X, T, WIDE, soft=w['soft'])
            elif kind == 'string': draw = sweep(to, B, vb, V, X, T, w['string'], sides=6, own=True, least=.2)
            elif kind == 'arrow': draw = sweep(to, B, vb, V, X, T, LONG, sides=8, own=True, least=.2)
            else: rest += fs; draw = plain
            if to is new: paint.append((T, X, draw))
        if rest:
            o = sub(q, rest); x = m.meshes; m.meshes = [o]; detail.refine(m); o = m.meshes[0]; m.meshes = x
            if w['deep'] and im is not None: swell(o, B, relief(im), {None: w['deep']}, w['limit'], 3, where=thick(np.array([P[list(f[0][:3])] for f in rest])))
            add(new, o)
        if not new.f: q.v, q.n, q.t, q.f = stay.v, stay.n, stay.t, stay.f; continue
        q.v, q.n, q.t, q.f = new.v, new.n, new.t, new.f
        if stay.f: stay.file = q.file; extra.append(stay)
        if im is None or not paint: continue
        same = [p for p in paint if p[2] is plain]; paint = [p for p in paint if p[2] is not plain]; paint.sort(key=lambda p: -np.ptp(p[0].reshape(-1, 2), axis=0).prod())
        if same: paint.append((np.concatenate([p[0] for p in same]), np.concatenate([p[1] for p in same]), plain))
        z = max(1, next(z for z in (16, 8, 4, 2, 1) if im.size[0] * im.size[1] * z * z <= 2 ** 18)); own = 'own' + name[:-4].lower() + ('b' if count else ''); mufiles.write(kalums.paint(im, paint, (im.size[0] * z, im.size[1] * z)).point(lambda c: c * w['tone']), os.path.join(folder, own + '.ozj')); q.file = own + '.jpg'
    for o in extra: o.tex = len(m.meshes); m.meshes.append(o)
    bmd.save(m, os.path.join(folder, name)); print(k, tell, [(q.file, len(q.v), len(q.f)) for q in m.meshes], flush=True)


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or TABLE: make(content, out, k)
