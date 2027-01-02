"""lapkoks.py <Content> <out Content>: the two leaf trees of Noria (Object23, Object24) with single leaves.

Every bough was one bent sheet with a picture of green scales with golden rims.  Now each scale is a leaf: they lie over each other in rows as in the
picture, point to the tip of the bough and stand out at its rim.  The old sheet stays under them.  A twig ties every bough to the tree, which
it swings with.  New picture: ownnoriascale.ozj, four leaves.
"""
import copy, os, sys
import numpy as np
from PIL import Image
from shapely.geometry import LineString, MultiPoint
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find, same_mean
from apali import pieces
from celms import Skin
from karogs import blur
PLACE = os.path.join('map', '03-Noria', 'objects')
unit = detail.unit


def picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'flower2.OZJ')).convert('RGB'), float); h, w = o.shape[:2]; used = o[:int(.62 * h), int(.14 * w):int(.76 * w)].reshape(-1, 3); gold = used[(used[:, 0] > used[:, 1] * 1.15) & (used[:, 0] > 120)].mean(0); green = used[(used[:, 1] > used[:, 0] * 1.5) & (used[:, 1] > 70)].mean(0); dark = used[used.sum(1) < 110].mean(0)
    S = 128; rg = np.random.default_rng(23); out = np.zeros((2 * S, 2 * S, 3)); noise = lambda r: (lambda a: a / a.std())(blur(rg.normal(0, 1, (S, S)), np.ones(2 * r + 1) / (2 * r + 1)))
    for c in range(4):
        t, s = np.mgrid[:S, :S]; t, s = (t + .5) / S, (s + .5) / S * 2 - 1; n = noise(5) * .05; k = lambda x, a, b: np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))
        rim = np.maximum(k(np.abs(s) + n, .50, .76), k(t + n, .78 - .06 * (c % 2), .95)); mid = np.exp(-(s / .10) ** 2); vein = np.abs(((t * 9 - np.abs(s) * 2.6 + c * .3) % 1) - .5) * 2; vein = np.clip((vein - .80) / .2, 0, 1) * (1 - mid)
        g = green * (.50 + .85 * np.exp(-((np.abs(s) - .32) / .34) ** 2) * k(t, .05, .5))[..., None] * (1 - .30 * vein)[..., None]; g = g * (1 - .45 * mid[..., None] * .7) + np.array([150, 170, 60]) * .30 * np.exp(-((s - .03) / .05) ** 2)[..., None]
        y = gold * (1.02 + .10 * np.sin(np.arctan2(s, t + .2) * 34 + n * 20) + noise(2) * .04)[..., None] * (1.12 - .35 * k(np.abs(s), .9, 1.0))[..., None]; a = g * (1 - rim[..., None]) + y * rim[..., None]; edge = np.exp(-((rim - .35) / .22) ** 2) * (rim > .02); a = a * (1 - .38 * edge)[..., None]
        root = (1 - k(t, .04, .52))[..., None]; a = a * (1 - .80 * root) + dark * .8 * root; spot = np.exp(-((s - .2 + .1 * c) ** 2 + ((t - .45) * 1.6) ** 2) / .0016)[..., None] * (c % 2); a = a * (1 - .5 * spot); i, j = divmod(c, 2); out[i * S:(i + 1) * S, j * S:(j + 1) * S] = a
    return np.clip(same_mean(out, np.full(out.shape[:2], 255.), used.mean(0) * 1.06), 0, 255)


def bough(q, P, faces, B, sk, trunk, twig, seed):
    rg = np.random.default_rng(seed); ids = sorted({i for f in faces for i in f[0]}); u = {v: q.t[t][0] for f in faces for v, t in zip(f[0], f[2])}; p = P[ids]; c = p.mean(0); d = np.linalg.svd(p - c)[2]; U = np.array([u[i] for i in ids]); tip, root = p[U > .68].mean(0), p[U < .18].mean(0)
    a = d[0] * (1 if (tip - root) @ d[0] > 0 else -1); n = d[2] * (1 if d[2][2] > 0 else -1); b = np.cross(n, a); L = (p - c) @ np.stack([a, b, n]).T; lo, hi = L[:, 0].min(), L[:, 0].max(); long = hi - lo; hull = MultiPoint(L[:, :2]).convex_hull; size = long / 131.
    def high(x, y): w = 1 / (np.hypot(L[:, 0] - x, L[:, 1] - y) ** 2 + (3.5 * size) ** 2) ** 1.5; return float(w @ L[:, 2] / w.sum())
    def across(x):
        g = hull.intersection(LineString([(x, -999), (x, 999)])); return (g.bounds[1], g.bounds[3]) if not g.is_empty and g.geom_type == 'LineString' else None
    rows = np.linspace(.80, .0, 8); leaf = .27 * long; half = .088 * long; bone = np.bincount([q.v[i][0] for i in ids]).argmax(); sk.bone, sk.R, sk.o = bone, B[bone][:3, :3], B[bone][:3, 3]; total = 0
    for r, f in enumerate(rows):
        x = lo + f * long; e = across(np.clip(x + leaf * .35, lo + 2, hi - 3)); w = (e[1] - e[0]) * .98; n_ = max(int(round(w / (half * 1.45))), 1); mid = (e[0] + e[1]) / 2; ys = mid + (np.arange(n_) - (n_ - 1) / 2) * (w / max(n_, 1)) + (half * .35 if r % 2 and n_ > 1 else 0) * (1 if r % 4 == 1 else -1)
        for y in ys:
            s = np.clip((y - mid) / max(w / 2, 1), -1, 1); turn = s * (.62 - .25 * f) + rg.normal(0, .07); g = rg.uniform(.88, 1.14); cell = rg.integers(4); way, side = np.array([np.cos(turn), np.sin(turn)]), np.array([-np.sin(turn), np.cos(turn)]); ids_ = []; back = np.array([x, y]) + side * 0
            for t in (0, .22, .48, .74, 1.):
                wide = half * g * np.sin(np.pi * (.16 + .84 * t) ** .85) ** .8 if t < 1 else 0; q0 = back + way * t * leaf * g; h0 = high(*q0) + size * (1.6 + 5.0 * t - 3.2 * t * t) - size * 9 * max(abs(s) - .55, 0) * t ** 2
                for k in (-1, 0, 1):
                    pt = q0 + side * k * wide; z = h0 - size * 1.7 * abs(k) * (wide / half); N = unit(n + b * (side[1] * k * .42) + a * (side[0] * k * .42) + a * (-.25 + .5 * t) + np.array([0, 0, .35])); W = c + a * pt[0] + b * pt[1] + n * z
                    ids_.append(sk.point(W, N, ((cell % 2 + .5 + k * .485) / 2, (cell // 2 + .01 + .98 * t) / 2)))
            for i in range(4):
                for k in (0, 1):
                    m = i * 3 + k; sk.face(ids_[m], ids_[m + 1], ids_[m + 4]); sk.face(ids_[m], ids_[m + 4], ids_[m + 3]) if i < 3 else None
            total += 1
    for i in ids: q.v[i] = (bone, 0, *(B[bone][:3, :3].T @ (P[i] - n * 6.5 * size + (c - P[i]) * .06 - B[bone][:3, 3])))
    foot = c + a * (lo + long * .10) + b * 0 + n * (high(lo + long * .1, 0) - 2.5 * size); near = trunk[np.argmin(np.linalg.norm((trunk - foot) * [1, 1, 1.3], axis=1))]; twig.bone, twig.R, twig.o = sk.bone, sk.R, sk.o      # the twig that holds it
    end = c + a * (lo + long * .62) + n * (high(lo + long * .62, 0) - 2.0 * size); t = np.linspace(0, 1, 8)[:, None]; bow = (1 - t) ** 2 * near + 2 * t * (1 - t) * (foot + [0, 0, -3]) + t * t * end; twig.limb(bow, np.linspace(3.4, 1.0, 8) * max(size, .8), 6, (.1, .45), (0, np.linalg.norm(end - near) / 120), uneven=.05); return total


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; stem, q = m.meshes; q.v = list(q.v); P, T = (np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in x.v]) for x in (q, stem)); new = copy.copy(q); new.file = 'ownnoriascale.jpg'; sk = Skin(new, B[0]); wood = copy.copy(stem); tw = Skin(wood, B[0]); n = 0
    for k, faces in enumerate(list(pieces(q, P))): n += bough(q, P, faces, B, sk, T, tw, int(name[-2:]) * 100 + k)
    detail.SHARP, detail.RIDGE = np.cos(np.radians([95, 120])); detail.ROUND, detail.BOX = np.radians([110, 135]); detail.BULGE = .2; detail.ROUNDS = 2; mesh = detail.Mesh(stem, B, 520.); mesh.refine(); mesh.store()
    a, b, c = len(stem.v), len(stem.n), len(stem.t); stem.v, stem.n, stem.t, stem.f = list(stem.v) + wood.v, list(stem.n) + wood.n, list(stem.t) + wood.t, list(stem.f) + [(tuple(i + a for i in f[0]), tuple(i + b for i in f[1]), tuple(i + c for i in f[2]), *f[3:]) for f in wood.f]
    new.tex = len(m.meshes); m.meshes.append(new); print(name, 'leaves', n, [(x.file, len(x.v), len(x.f)) for x in m.meshes]); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in ('Object23', 'Object24'): bmd.save(make(content, name), os.path.join(folder, name + '.bmd'))
    mufiles.write(Image.fromarray(picture(os.path.join(content, PLACE)).round().astype(np.uint8), 'RGB'), os.path.join(folder, 'ownnoriascale.ozj'))
