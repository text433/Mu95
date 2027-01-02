"""ledus.py <Content> <out Content> [Ice01 Ice02 Blizzard]: the ice of the spells, cut as real crystals.

Every crystal was a bar of ten faces on which one smeared picture was stretched.  Now it has narrow cut edges and a point of facets, and its light is worked
out: rays go into the ice, bend and run from wall to wall (juveli.stone).  Places, sizes, movement and the colors of the old picture stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt, gaussian_filter
from scipy.spatial import ConvexHull
import bmd, mufiles
from apali import pieces
from juveli import stone, lay
MODELS = os.path.join('effect', 'model')
# width of the picture, width of cut edges and points, slope of the facets
TABLE = {'Ice01': (1024, .014, .02, .07), 'Ice02': (128, .03, .04, .08), 'Blizzard': (256, .02, .03, .08)}


def make(content, out, name):
    w, edge, point, tilt = TABLE[name]; src = os.path.join(content, MODELS, name); m = bmd.load(os.path.join(src, name + '.bmd')); q = m.meshes[0]; old = np.asarray(mufiles.read(os.path.join(content, MODELS, 'Blizzard', 'Ice.ozj')).convert('RGB'), float)
    was_ = old.mean(); flat = old.mean((0, 1)) * 1.9; old = flat + (gaussian_filter(old, (6, 6, 0), mode='wrap') - flat) * .30        # its white spots were the light; here that is worked out
    P = np.array([v[2:5] for v in q.v], float); parts = pieces(q, P + np.array([[v[0] * 1000, 0, 0] for v in q.v])); jobs = []
    for p in parts:
        ids = sorted({i for f in p for i in f[0][:3]}); uv = {}
        for f in p:
            for i, t in zip(f[0][:3], f[2][:3]): uv[i] = q.t[t][:2]
        X, k = np.unique(np.round(P[ids], 2), axis=0, return_index=True); H = ConvexHull(X); F = H.simplices; T = np.array([uv[ids[j]] for j in k], float); jobs.append((q.v[ids[0]][0], X, F, T[F]))
    long = [np.ptp(j[1], 0).max() for j in jobs]; cells = [w if len(jobs) == 1 else int(np.clip(round(l / max(long) * 5), 2, 5)) * 64 for l in long]; at, x, y, high = {}, 0, 0, 0
    for i in sorted(range(len(jobs)), key=lambda i: -cells[i]):
        if x + cells[i] > w: x, y, high = 0, y + high, 0
        at[i] = (x, y); x += cells[i]; high = max(high, cells[i])
    h = 2 ** int(np.ceil(np.log2(y + high))); sheet = np.zeros((h, w, 3)); shade = Image.new('F', (w, h), 1.); rims = Image.new('L', (w, h)); rg = np.random.default_rng(3); q.v, q.n, q.t, q.f = [], [], [], []
    for i, (bone, X, F, T) in enumerate(jobs):
        n = cells[i]; f = 20 / np.ptp(X, 0).max(); polys, image, was, now = stone(X * f, F, T, old, dict(edge=edge, point=point, tilt=tilt, tone=1.15, deep=.35), n); x, y = at[i]; sheet[y:y + n, x:x + n] = image; start = len(q.t); wide = max(1, n // 96)
        for v_, p_, t_ in polys: r = [(float(a[0]) + x, float(a[1]) + y) for a in t_]; ImageDraw.Draw(shade).polygon(r, fill=float(np.exp(rg.uniform(-.75, .75)))); ImageDraw.Draw(rims).line(r + r[:1], fill=int(rg.integers(110, 256)), width=wide)
        lay(q, bone, [(v, p / f, t) for v, p, t in polys], 1, (x, y))
        for j in range(start, len(q.t)): q.t[j] = (q.t[j][0] / w, q.t[j][1] / h, *q.t[j][2:])
    lit = sheet.sum(-1) > 0; L = sheet.mean(-1, keepdims=True) / 255; hue = sheet / 255 / np.maximum(L, 1e-3); hue = hue * .25 + .75 * (flat / flat.mean()) ** 1.25; g = L ** 2.3 * np.asarray(shade)[..., None]          # the game adds the light of the ice to what is behind it: the facets must differ and the edges shine
    for _ in range(4): g = np.clip(g * (was_ * 1.35 / 255 / g[lit].mean()), 0, 1.3)        # as dark as it was, with bright glints
    t = np.clip((g - .42) * 1.5, 0, 1); g = np.clip(g * (hue * (1 - t) + 1.15 * t), 0, 1)
    rim = gaussian_filter(np.asarray(rims, float) / 255, .7)[..., None]; g = np.clip(g + rim * (.30 + .9 * g) * np.array([.80, .95, 1.]), 0, 1)
    far, near = distance_transform_edt(~lit, return_indices=True); g = np.where(far[..., None] < 12, g[near[0], near[1]], 0)          # no black dots from beside the facets
    sheet = g * 255; q.file = 'own' + name.lower() + '.jpg'; d = os.path.join(out, MODELS, name); os.makedirs(d, exist_ok=True); mufiles.write(Image.fromarray(np.uint8(np.clip(sheet, 0, 255))), os.path.join(d, q.file[:-3] + 'ozj')); bmd.save(m, os.path.join(d, name + '.bmd')); print(name, len(jobs), 'crystals', len(q.f), 'faces', (w, h), 'tone', was_.round(1), sheet[sheet.sum(-1) > 0].mean().round(1))


if __name__ == '__main__':
    for name in sys.argv[3:] or TABLE: make(*sys.argv[1:3], name)
