"""klintis.py <Content> <out Content> [map/ObjectNN ...]: the last rocks and trees that still had the old look.

Atlans: the two reefs (Object02, Object03) get the relief of their own picture; on the second the picture was pulled into long streaks, there it lies evenly now.
Noria: the green tree with orange bark (Object26) gets knots and rings.  Tarkan: the bent pillars and the dune of ribbed sandstone (Object12, Object13, Object14) get real ribs.
Blood Castle: the stones that hang in the air (Object22) lose their corners and get rough faces.
Devias: the ice floes (Object08, Object09) have a broken rim and cracks.
Lost Tower: the broken pillars (Object15, Object16) are weathered stone.
Places, sizes and pictures stay, so the colours do too.  Afterwards: vieglak.py, arpuse.py.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from apali import pieces
from laukakmeni import finer, put
from muskuli import swell
from ozols import find
from tuksnesis import relief
from zobeni import thick
unit = detail.unit; at = lambda k: os.path.join('map', k, 'objects')
# picture: how deep, the longest edge, blur of the relief, blur of the surroundings (of 256), grey steps for full height; the size of the picture where it has to be laid anew
REEF = (11., 13., 2., 13., 16.)
RAISED = {'07-Atlans/Object02': ('sea01', *REEF, 0), '07-Atlans/Object03': ('sea01', *REEF, .0046), '03-Noria/Object26': ('treea03', 2.4, 6., 2., 13., 20., 0),
          '08-Tarkan/Object12': ('sf', 1.5, 6., 3., 18., 20., 0), '08-Tarkan/Object14': ('sf', 3.2, 10., 3., 18., 20., 0), '08-Tarkan/Object13': ('sf2', 9., 15., 3.4, 18., 18., 0),
          '04-LostTower/Object15': ('re_04', 3.6, 6., 3.4, 16., 11., 0), '04-LostTower/Object16': ('re_04', 3.2, 6., 3., 16., 11., 0)}
STONES, FLOES = ('11-BloodCastle/Object22',), ('02-Devias/Object08', '02-Devias/Object09')


def corners(q, B): return np.array([[[*(B[q.v[i][0]][:3] @ [*q.v[i][2:5], 1]), *q.t[t][:2]] for i, t in zip(f[0][:3], f[2][:3])] for f in q.f])


def laid(tri, scale):
    """The picture laid evenly from the side that each part faces; neighbours agree on the side, so that the seams are few."""
    P = tri[:, :, :3]; n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); c = P.mean(1); soft = np.array([(n * np.exp(-((c - x) ** 2).sum(1) / 2 / 55. ** 2)[:, None] * (n @ m > 0)[:, None]).sum(0) for x, m in zip(c, n)]); side = np.abs(soft * (1, 1, .8)).argmax(1); out = tri.copy()
    for k, (a, b) in enumerate(((1, 2), (0, 2), (0, 1))): w = side == k; out[w, :, 3] = P[w][:, :, a] * scale + .37 * k; out[w, :, 4] = -P[w][:, :, b] * scale + .21 * k
    return out


def raised(content, f, m, B):
    pic, deep, limit, fine, broad, gain, scale = RAISED[f]
    for q in m.meshes:
        if q.file.lower().rsplit('.', 1)[0] != pic: continue
        bone = q.v[0][0]
        if scale: tri = laid(finer(corners(q, B), 30.), scale); q.v, q.n, q.t, q.f = [], [], [], []; put(q, B, tri, bone, .5)
        X = corners(q, B)[:, :, :3].reshape(-1, 3); foot, high = X[X[:, 2].argmin()], X[:, 2].max(); calm = {'Object13': lambda P: np.clip(np.linalg.norm((P - foot)[:, :2], axis=1) / 70. - .2, 0, 1) * np.clip((high - P[:, 2]) / 30. - .1, 0, 1),      # a bowl: still at the rim and where all ribs meet
                                                                                                             'Object12': lambda P: np.clip((high - P[:, 2]) / 50. - .6, .0, 1), 'Object14': lambda P: np.clip((high - P[:, 2]) / 70. - .8, .0, 1)}        # still around the mouth
        where = calm[f.split('/')[1]] if f.split('/')[1] in calm else thick(X.reshape(-1, 3, 3), *((14., 40.) if f.startswith('07') else (5., 14.)))            # thin peaks would fold over
        swell(q, B, relief(mufiles.read(find(os.path.join(content, at(f.split('/')[0])), pic + '.OZJ')), fine, broad, gain), {None: deep}, limit, 4, (), .3, tile=True, where=where)


def rough(Y, rg, size, high): return 1 + sum(g * np.sin(Y @ rg.normal(0, 1, (4, 3)).T / size * k / 2 + rg.uniform(0, 6, 4)).mean(1) for k, g in ((7., 2 * high), (17., high)))[:, None]


def cut(Y, d, reach, k=90.):
    """Planes d (rows) cut off what is farther out than `reach`; worn, not sharp."""
    with np.errstate(divide='ignore', invalid='ignore'): s = np.where(Y @ d.T > 1e-6, reach / (Y @ d.T), 9.)
    return Y * np.clip(-np.log(np.exp(-k * s).sum(1) + np.exp(-k)) / k, .6, 1.)[:, None]


def stone(tri, rg):
    X = tri[:, :, :3].reshape(-1, 3); c = (X.min(0) + X.max(0)) / 2; A = np.linalg.svd(X - X.mean(0), full_matrices=False)[2]; Y = (X - c) @ A.T; half = np.abs(Y).max(0); w = np.array([(a, b, e) for a in (-1, 0, 1) for b in (-1, 0, 1) for e in (-1, 0, 1) if abs(a) + abs(b) + abs(e) > 1], float)
    d = unit((w + rg.normal(0, .22, w.shape)) / half); reach = (Y @ d.T).max(0) * np.where(np.abs(w).sum(1) > 2, rg.uniform(.74, .93, len(w)), rg.uniform(.88, .98, len(w))); Y = cut(Y, d, reach) * rough(Y, rg, half.mean(), .012); out = tri.copy(); out[:, :, :3] = (c + Y @ A).reshape(-1, 3, 3); return out


def floe(tri, rg):
    """The rim breaks off along straight lines, only sideways; the top stays level, with shallow cracks."""
    X = tri[:, :, :3].reshape(-1, 3); c = (X.min(0) + X.max(0)) / 2; Y = X - c; half = np.ptp(X, axis=0) / 2; n = 15; a = (np.arange(n) + rg.uniform(-.35, .35, n)) * 2 * np.pi / n; lean = rg.uniform(-.35, .2, n); d = np.c_[np.cos(a), np.sin(a), lean]; reach = (Y[:, :2] @ d[:, :2].T).max(0) * rg.uniform(.82, 1., n)
    h = Y[:, :2] @ d[:, :2].T; k = 220.
    with np.errstate(divide='ignore', invalid='ignore'): s = np.where(h > 1e-6, (reach - lean * Y[:, 2:]) / h, 9.)
    Y[:, :2] *= np.clip(-np.log(np.exp(-k * s).sum(1) + np.exp(-k)) / k, .7, 1.)[:, None]; up = np.clip(Y[:, 2] / half[2] + .6, 0, 1)
    for _ in range(3): w = rg.uniform(0, 2 * np.pi); h = Y[:, :2] @ (np.cos(w), np.sin(w)) + 9 * np.sin(Y[:, :2] @ (-np.sin(w), np.cos(w)) / 24 + rg.uniform(0, 6)) - rg.uniform(-.5, .5) * half[:2].mean(); Y[:, 2] -= 2.6 * np.exp(-(h / 4.5) ** 2) * up
    w = np.arctan2(Y[:, 1], Y[:, 0]); teeth = np.interp(w, np.linspace(-np.pi, np.pi, 41), np.r_[t := rg.uniform(0, 1, 40), t[0]]); out_ = np.clip(np.linalg.norm(Y[:, :2] / half[:2], axis=1) / .8 - .5, 0, 1); Y[:, :2] *= (1 - .07 * teeth * out_)[:, None]                 # small bites out of the rim
    Y[:, 2] += .9 * np.sin(Y[:, :2] @ rg.normal(0, .05, (4, 2)).T + rg.uniform(0, 6, 4)).sum(1) * .5; out = tri.copy(); out[:, :, :3] = (c + Y).reshape(-1, 3, 3); return out


def make(content, f):
    d, name = f.split('/'); m = bmd.load(find(os.path.join(content, at(d)), name + '.bmd')); rg = np.random.default_rng(int(name[-2:]))
    if f in RAISED: detail.refine(m)
    B = [np.array(b) for b in detail.pose(m)]
    if f in RAISED: raised(content, f, m, B); return m
    for q in m.meshes:
        T = corners(q, B); parts = pieces(q, np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v])); where = {id(x): i for i, x in enumerate(q.f)}; sets = [[where[id(x)] for x in g] for g in parts]; bone = [q.v[g[0][0][0]][0] for g in parts]; q.v, q.n, q.t, q.f = [], [], [], []
        for g, b in zip(sets, bone): t = T[g]; put(q, B, stone(finer(t, 13.), rg) if f in STONES else floe(finer(t, 7.), rg), b)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for f in sys.argv[3:] or [*RAISED, *STONES, *FLOES]:
        m = make(content, f); d, name = f.split('/'); os.makedirs(os.path.join(out, at(d)), exist_ok=True); bmd.save(m, os.path.join(out, at(d), name + '.bmd')); print(f, [(q.file, len(q.v), len(q.f)) for q in m.meshes], flush=True)
