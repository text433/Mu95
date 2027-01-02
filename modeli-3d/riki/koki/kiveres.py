"""kiveres.py <Content> <out Content> [10-Vine ...]: the helmets, on the head of every hero and the first thing one looks at.

They were 35 to 200 flat faces.  Now the shell is round (lokani.Skin: curved faces through the old points), the lines of its redrawn picture stand out as
relief, every open edge is rolled over a wire, and the ears and wings that were single sheets have a back.  Points, pictures and colors stay.
At the end the points that do not show are taken out (fewer).
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image
import bmd, detail
from lokani import Skin, poses, unit
from zobeni import relief, look
from jajamie import fewer
REDRAWN = os.path.join(here, '..', '..', 'teksturas', 'set'); KEEP = ('hide', 'skin', 'level', 'hair', 'guard_hair')
# crease: edges sharper than this (degrees) stay; deep: height of the relief; fine, broad: its sharpness in dots; round: how full the curves are; old: edges shaded smoothly before are soft; rim: thickness of the rolled edge; fold: an edge sharper than this gets one too; far, turn: how much may change when points are taken out; tone: how bright it is among the colors along the edge
USUAL = dict(crease=62, deep=.42, fine=3.2, broad=16., rim=.38, step=1., fold=100, tone=.62, cloth=(), round=1., old=True, far=.12, turn=.3)
TABLE = {
    '00-Bronze': {}, '01-Dragon': {}, '02-Pad': {}, '03-Legendary': {}, '04-Bone': dict(fold=181, deep=.3, round=.55), '05-Leather': {}, '06-Scale': {}, '07-Sphinx': dict(cloth=('head_09b',)), '08-Brass': {}, '09-Plate': dict(old=False, crease=48, deep=.3),
    '10-Vine': {}, '11-Silk': dict(round=.8, rim=0), '12-Wind': dict(deep=.2, fine=5.), '13-Spirit': {}, '14-Guardian': dict(deep=.16, round=.6), '16-BlackDragon': {}, '17-DarkPhoenix': dict(deep=.24, fine=5.), '18-GrandSoul': dict(deep=.26, fine=5.), '19-Divine': {}, '21-GreatDragon': {},
}


def hard(s, angle=None):
    """The edges that are open or sharp; with `angle` only the open ones and those folded more than that."""
    u = unit(s.flat()); c = np.cos(np.radians(angle)) if angle else 9
    return [k for k, v in s.edge.items() if not s.soft[k] and (angle is None or len(v) == 1 or u[v[0]] @ u[v[1]] < c)]


def lines(P, edges, turn=55.):
    """Edges as long lines, parted where they fork or turn sharply."""
    at = {}; c = np.cos(np.radians(turn)); [(at.setdefault(a, []).append(b), at.setdefault(b, []).append(a)) for a, b in edges]
    def on(a, b):                                            # the point after b when coming from a
        if len(at[b]) != 2: return None
        n = at[b][0] if at[b][1] == a else at[b][1]; return n if unit(P[b] - P[a]) @ unit(P[n] - P[b]) > c else None
    left = {tuple(sorted(e)) for e in edges}; out = []
    for e in list(left):
        if e not in left: continue
        left.discard(e); l = list(e)
        for way in (0, 1):
            while True:
                n = on(l[-2], l[-1]); k = None if n is None else tuple(sorted((l[-1], n)))
                if k not in left: break
                left.discard(k); l.append(n)
            l.reverse()
        out.append(l)
    return out


def rounded(s, length, times, full=1.):
    """Skin.cut, with the sharp and open edges bent into arcs too, so that an outline is no longer a polygon."""
    for _ in range(times):
        H = hard(s); P = s.P; near = {}; [(near.setdefault(a, []).append(b), near.setdefault(b, []).append(a)) for a, b in H]; put = {}; n = len(P)
        for (a, b), js in s.edge.items():
            d = P[b] - P[a]; l = np.linalg.norm(d)
            if l <= length or s.across(a, b): continue
            if not s.soft[a, b]:
                def lean(p, o, e):                           # the direction of the line in p, which goes on to o
                    k = [x for x in near[p] if x != o]; k = [x for x in k if unit(P[p] - P[x]) @ e > .5]; return unit(e + unit(P[p] - P[k[0]])) if len(k) == 1 else e
                e = d / l; put[n] = (P[a] + P[b]) / 2 + (lean(a, b, e) + lean(b, a, -e)) * l / 8
            n += 1
        was = len(P); s.cut(length, 1, full)
        if len(s.P) == was: break
        for k, p in put.items(): s.P[k] = p
    return s


def shell(m, q, crease, old=True):
    """The skin of a mesh; an edge that the old model shaded smoothly is soft, however much it bends."""
    s = Skin(m, q, crease=crease); R = [B[:3, :3] for B in s.G[0][0]]; near = {}; j = 0; u = unit(s.flat())
    for f in q.f:
        P = [s.G[0][0][q.v[i][0]][:3] @ [*q.v[i][2:5], 1] for i in f[0][:3]]; k = [tuple(np.round(p, 1)) for p in P]
        if len(set(k)) < 3: continue
        n = [unit(R[q.n[i][0]] @ np.array(q.n[i][2:5])) for i in f[1][:3]]; F = s.F[j]; [near.setdefault(tuple(sorted((int(F[i]), int(F[(i + 1) % 3])))), []).append({int(F[i]): n[i], int(F[(i + 1) % 3]): n[(i + 1) % 3]}) for i in range(3)]; j += 1
    also = {k for k, v in near.items() if len(v) == 2 and all(v[0][p] @ v[1][p] > .97 for p in k) and (lambda f: u[f[0]] @ u[f[1]] > -.1)(s.edge[k])}; s.corners(crease, also if old else ()); return s


def roll(m, q, C, R, W, U, N, O):
    """A wire round an edge, lit as if the sheet itself turned over there: no dark groove between the two.  N: the way the sheet looks, O: where it ends."""
    C = np.array(C, float); t = unit(np.gradient(C, axis=0)); N = np.array(N, float); N = N - (N * t).sum(1, keepdims=True) * t
    for i in range(1, len(N)): N[i] = N[i] if N[i] @ N[i - 1] >= 0 else -N[i]
    N = unit(N); side = np.cross(t, N); side = side * np.where((side * O).sum(1, keepdims=True) < 0, -1, 1); a = np.radians([180, 120, 60, 0, -60, -120, -180]); k = len(a); D = np.cos(a)[None, :, None] * side[:, None] + np.sin(a)[None, :, None] * N[:, None]; f = np.array([0, 0, .5, 1, .5, 0, 0]); g = np.array([1, 1, .87, 0, -.87, -1, -1])
    P = (C[:, None] + np.array(R)[:, None, None] * D).reshape(-1, 3); L = unit(f[None, :, None] * side[:, None] + g[None, :, None] * N[:, None]).reshape(-1, 3); T = np.repeat(np.array(U, float)[:, :1], k, 1).reshape(-1, 2); D = D.reshape(-1, 3)
    F = np.array([x for i in range(len(C) - 1) for j in range(k - 1) for b in [i * k + j] for x in ((b, b + k + 1, b + 1), (b, b + k, b + k + 1))]); w = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); F = np.where((np.einsum('ij,ij->i', w, D[F].mean(1)) < 0)[:, None], F[:, ::-1], F)
    return Skin.raw(m, q, P, F, T[F], np.repeat(np.array(W, float), k, 0), L)


def helmet(m, q, im, how):
    s = shell(m, q, how['crease'], how['old']); area = np.linalg.norm(s.flat(), axis=1).sum() / 2; rounded(s, max(how['step'], (area / .21 / 13000) ** .5), 6, how['round']); H = relief(im, how['fine'], how['broad'], 30.); e = hard(s); A = s.P[sorted({p for k in e for p in k})] if e else np.full((1, 3), 1e6); P = s.P.copy()
    far = np.clip(np.array([np.sqrt(((A - p) ** 2).sum(1).min()) for p in P]) / 2.2, 0, 1); far = far * far * (3 - 2 * far); z = np.zeros(len(P)); k = np.zeros(len(P)); h = look(H, s.T.reshape(-1, 2)); np.add.at(z, s.F.ravel(), h); np.add.at(k, s.F.ravel(), 1); before = s.flat(); s.P = P + s.points() * (z / np.maximum(k, 1) * far * how['deep'])[:, None]; s.N = unit(s.N + (s.spread(s.flat()) - s.spread(before))); free = np.ones(len(P), bool); free[sorted({p for k in e for p in k})] = False; n = s.points(); s.N = np.where(free[s.F][..., None], n[s.F], s.N); rods = []; place = {}
    for j, f in enumerate(s.F):
        for i in range(3): place.setdefault(int(f[i]), (j, i))
    for p in lines(s.P, hard(s, how['fold']) if how['rim'] else []):
        near = [s.edge[tuple(sorted(e))][0] for e in zip(p, p[1:])]; near.append(near[-1]); N = np.array([s.N[j][list(s.F[j]).index(a)] for a, j in zip(p, near)]); O = np.array([s.P[a] - s.P[s.F[j]].mean(0) for a, j in zip(p, near)]); C = s.P[p]; l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))]
        if l[-1] < 2.5: continue
        k = np.unique(np.searchsorted(l, np.linspace(0, l[-1], max(3, int(l[-1] / 1.1) + 1))).clip(0, len(l) - 1)); p, C, l, N, O = [p[i] for i in k], C[k], l[k], N[k], O[k]
        U = []
        for a in p: j, i = place[a]; t = s.T[j]; d = (t.mean(0) - t[i]) * 1.3 / max(.2, np.linalg.norm(s.P[s.F[j]].mean(0) - s.P[a])); U.append((t[i] + d * .4, t[i] + d))
        G = np.asarray(im, float)[..., :3]; U = np.array(U); x = G[(U[:, 1, 1] * G.shape[0]).astype(int).clip(0, G.shape[0] - 1), (U[:, 1, 0] * G.shape[1]).astype(int).clip(0, G.shape[1] - 1)]; k = np.argsort(x @ [.3, .59, .11]); n = len(k); k = k[int(n * max(0, how['tone'] - .15)):int(n * min(1, how['tone'] + .15)) + 1]; best = k[np.abs(x[k] - np.median(x[k], 0)).sum(1).argmin()]; U[:] = U[best][1]      # one color for the whole wire: a usual one among those of that brightness
        end = np.minimum(1, (.35 + np.minimum(l, l[-1] - l) / 2.5)) if p[0] != p[-1] else np.ones(len(p)); rods.append((C, end * how['rim'], s.W[p], U, N, O))
    s.store(q, steps=1)
    for x in rods: roll(m, q, *x).store(q, first=False, steps=1)
    return s


def make(content, out, d):
    f = next(x for x in sorted(os.listdir(os.path.join(content, 'set', d))) if x.lower().startswith('helm') and x.lower().endswith('.bmd')); m = bmd.load(os.path.join(content, 'set', d, f)); how = {**USUAL, **TABLE[d]}; was = [len(q.f) for q in m.meshes]; bones = sorted({v[0] for q in m.meshes for v in q.v})
    for q in m.meshes:
        n = q.file.lower().rsplit('.', 1)[0]; shelf = os.path.join(REDRAWN, d); pic = next((x for x in os.listdir(shelf) if x.lower().startswith(n + '.ozj')), None)
        if n.startswith(KEEP[:-1]) or n in how['cloth']: shell(m, q, 75).cut(2.6, 2).store(q, steps=1); continue
        if q.file.lower().endswith('.tga') or not pic: continue
        helmet(m, q, Image.open(os.path.join(shelf, pic)).convert('RGB'), how)
    full = sum(len(q.f) for q in m.meshes); fewer(m, far=how['far'], turn=how['turn'], dots=5.)
    os.makedirs(os.path.join(out, 'set', d), exist_ok=True); bmd.save(m, os.path.join(out, 'set', d, f)); print(d, f, 'bones', bones, len(m.bones), was, full, [len(q.f) for q in m.meshes], flush=True)


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for d in sys.argv[3:] or TABLE: make(content, out, d)
