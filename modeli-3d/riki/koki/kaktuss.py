"""kaktuss.py <Content> <out Content> [ObjectNN ...]: the cacti of Tarkan (test3: Object21, Object26; test4: Object22, Object25).

They were smooth sticks with the ribs and the spines painted on.  Now the ribs stand out and the furrows go in between them where the picture shows them,
and on every rib grow bundles of thin spines.  Sizes, places and the picture stay, so the colours are the same.
"""
import copy, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from karogs import blur
from kugis import weld
from muskuli import swell
from ozols import find
PLACE = os.path.join('map', '08-Tarkan', 'objects')
unit = detail.unit


def ribs(im):
    """-1..1 over the picture: the rows of spines are the ridges, the dark lines between them the furrows."""
    L = np.asarray(im.convert('L').resize((256, 256)), float); g = lambda r: (lambda x: np.exp(-(x / r) ** 2 / 2) / np.exp(-(x / r) ** 2 / 2).sum())(np.arange(-int(3 * r), int(3 * r) + 1)); pad = np.pad(L, ((110, 110), (110, 110)), mode='wrap')
    def smooth(a, v, u): a = np.apply_along_axis(lambda c: np.convolve(c, g(v), 'same'), 0, a); return np.apply_along_axis(lambda c: np.convolve(c, g(u), 'same'), 1, a)
    fine, wide = smooth(pad, 30, 4.)[110:-110, 110:-110], smooth(pad, 34, 17.)[110:-110, 110:-110]; H = np.tanh((fine - wide) / 6.5); return H


def spines(q, B, H, im, size, rg):
    """Bundles of needles on the ridges: three flat slivers each."""
    L = np.asarray(im.convert('L').resize((256, 256)), float); spots = []
    for y in range(4, 256, 15):
        row = H[y]; spots += [(x / 256, (y + rg.uniform(-3, 3)) / 256) for x in range(256) if row[x] > .25 and row[x] >= row[x - 1] and row[x] > row[(x + 1) % 256]]
    spots = np.array(spots); new, made = [], 0; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); N = np.array([B[n[0]][:3, :3] @ n[2:5] for n in q.n])
    for f in q.f:
        t = np.array([q.t[i][:2] for i in f[2][:3]]); D = np.array([t[1] - t[0], t[2] - t[0]]).T
        if abs(np.linalg.det(D)) < 1e-8: continue
        lo, hi = np.floor(t.min(0)).astype(int), np.floor(t.max(0)).astype(int); I = np.linalg.inv(D)
        for i in range(lo[0], hi[0] + 1):
            for j in range(lo[1], hi[1] + 1):
                w = (spots + (i, j) - t[0]) @ I.T; ok = (w[:, 0] >= 0) & (w[:, 1] >= 0) & (w.sum(1) < 1)
                for s, (a, b) in zip(spots[ok], w[ok]): p = P[list(f[0][:3])]; n = N[list(f[1][:3])]; new.append((p[0] + a * (p[1] - p[0]) + b * (p[2] - p[0]), unit(n[0] + a * (n[1] - n[0]) + b * (n[2] - n[0])), s, q.v[f[0][0]][0]))
    far = []
    for p, n, s, bone in new:
        if far and np.linalg.norm(np.array(far) - p, axis=1).min() < size * .8: continue
        far.append(p); x, y = int(s[0] * 256) % 256, int(s[1] * 256) % 256; a, b = np.meshgrid(np.arange(x - 7, x + 8) % 256, np.arange(y - 7, y + 8) % 256); k = np.argmax(L[b, a]); uv = (float((a.flat[k] + .5) / 256), float((b.flat[k] + .5) / 256)); side = unit(np.cross(n, (0, 0, 1.)) + 1e-6); up = np.cross(side, n); R, o = B[bone][:3, :3], B[bone][:3, 3]; made += 1; turn = rg.uniform(0, .6)
        for w in (0, 2.1, 4.2):
            d = unit(n + .85 * (np.cos(w + turn) * side + np.sin(w + turn) * up)); e = unit(np.cross(d, n)) * size * .07; long = size * rg.uniform(.8, 1.3); k = len(q.v)
            for z in (p - n * .4 - e, p - n * .4 + e, p + d * long): q.v.append((bone, 0, *(R.T @ (z - o)))); q.n.append((bone, 0, *(R.T @ n), 0, 0)); q.t.append(uv)
            q.f += [((k, k + 1, k + 2),) * 3 + (b'',), ((k + 2, k + 1, k),) * 3 + (b'',)]
    return made


def along(q, B, wide):
    """The share of the depth for a place: 1 where the ribs of the picture run along the stem, 0 where they go round it, as on some arms."""
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); mid, nrm, way = [], [], []
    for f in q.f:
        p, t = P[list(f[0][:3])], np.array([q.t[i][:2] for i in f[2][:3]]); D = np.array([t[1] - t[0], t[2] - t[0]]); n = np.cross(p[1] - p[0], p[2] - p[0])
        if abs(np.linalg.det(D)) < 1e-9 or np.linalg.norm(n) < 1e-4: continue
        mid.append(p.mean(0)); nrm.append(unit(n) * np.linalg.norm(n) ** .5); way.append(unit(np.linalg.solve(D, np.array([p[1] - p[0], p[2] - p[0]]))[1]))
    mid, nrm, way = map(np.array, (mid, nrm, way)); share = []
    for p, d in zip(mid, way): near = np.linalg.norm(mid - p, axis=1) < wide; s, V = np.linalg.svd(nrm[near], full_matrices=False)[1:]; x = abs(V[-1] @ d) if near.sum() > 4 else 0; share.append(np.clip((x - .72) / .2, 0, 1))
    share = np.array(share)
    def where(at): w = np.exp(-(np.linalg.norm(at[:, None] - mid[None], axis=2) / (wide * .3)) ** 2) + 1e-9; return (w * share).sum(1) / w.sum(1)
    return where


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]; rg = np.random.default_rng(int(name[-2:]))
    for q in m.meshes:
        q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f); im = mufiles.read(find(os.path.join(content, PLACE), q.file.rsplit('.', 1)[0] + '.OZJ')).convert('RGB'); H = ribs(im); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); high = np.ptp(P[:, 2]); swell(q, B, H, {None: 2.3 if high > 130 else 1.7}, 8. if high > 200 else 6.5 if high > 130 else 5., 4, where=along(q, B, 24. if high > 130 else 17.)); body = len(q.f); made = spines(q, B, H, im, 5.2 if high > 130 else 4.2, rg); weld(q); print(name, q.file, body, 'faces', made, 'bundles')
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object21', 'Object22', 'Object25', 'Object26'): bmd.save(make(content, name), os.path.join(folder, name + '.bmd'))
