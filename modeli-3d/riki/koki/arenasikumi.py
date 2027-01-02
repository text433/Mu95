"""arenasikumi.py <Content> <out Content>: the wooden fence (Object11) and the garland of leaves (Object13) of the Arena.

The rails and posts of the fence were plain boxes: now they are hewn beams with worn edges, held by iron bands and round nails.  The garland was a row of
stiff cards with a picture of 16 points: now every leaf is bent along its rib and has its veins, and they hang on a laid vine; the lion heads stand out.
Places, sizes and colours stay.  New picture: ownarenaleaf.ozt.
"""
import copy, os, sys
import numpy as np
from PIL import Image, ImageFilter
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles, virves
from apali import pieces
from celms import Skin
from kugis import weld
from laudis import space, sub
from muskuli import relief, swell
from ozols import find, same_mean, spread
from smede import add
PLACE = os.path.join('map', '06-Arena', 'objects')
unit = detail.unit


def beam(q, B, box, axis, uv, rg, worn=1.6, parts=9, grow=0.):
    """A beam in a box: eight sides, the edges worn away a little more here and there.  uv(along 0..1, around 0..1)."""
    lo, hi = np.array(box[0], float) - grow, np.array(box[1], float) + grow; lo[axis] += grow; hi[axis] -= grow; a, b = [k for k in range(3) if k != axis]; c = (lo + hi) / 2; w, h = (hi - lo)[a] / 2, (hi - lo)[b] / 2; x = copy.copy(q); s = Skin(x, B, 0); rows, tex, mid = [], [], []
    for i, f in enumerate([0, *np.linspace(0, 1, parts), 1]):
        cap = i in (0, parts + 1); e = worn * (1 + .5 * rg.normal(0, .5, 4)).clip(.5, 2); end = .90 if i in (1, parts) else 1.; p = []
        for k, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
            u, v = np.array([sx * w, sy * (h - e[k])]), np.array([sx * (w - e[k]), sy * h]); p += [u, v] if k % 2 == 0 else [v, u]
        p = np.array(p + p[:1]) * (0. if cap else end) + (0 if cap else rg.normal(0, .12, 2)); row = np.zeros((9, 3)); row[:, axis] = lo[axis] + (hi - lo)[axis] * f; row[:, a] = c[a] + p[:, 0]; row[:, b] = c[b] + p[:, 1]; rows.append(row); around = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]; tex.append([uv(f, t) for t in (around / around[-1] if around[-1] else np.linspace(0, 1, 9))]); mid.append(row.mean(0))
    out = np.eye(3)[axis]; s.grid(rows, tex, lambda i, j, p: (-out if i == 0 else out) if i in (0, parts + 1) else p - mid[i]); return x


def nail(q, B, c, n, r, high, uv):
    n = unit(np.array(n, float)); x = unit(np.cross(n, (.3, .2, 1))); y = np.cross(n, x); a = np.arange(8) / 7 * 2 * np.pi; c = np.array(c, float); k = copy.copy(q); s = Skin(k, B, 0); rows = [[c + n * high * h + r * w * (np.cos(t) * x + np.sin(t) * y) for t in a] for w, h in ((1, 0), (.92, .45), (.55, .85), (0, 1))]; s.grid(rows, [[uv] * 8] * 4, lambda i, j, p: p - c + n * .2); return k


def fence(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object11.bmd')); q = m.meshes[0]; B = np.array(detail.pose(m)[0]); P = space(q, [B]); rg = np.random.default_rng(11); new = []; iron = (.6035, .012)
    boxes = [(P[i].min(0), P[i].max(0)) for g in pieces(q, P) for i in [sorted({k for f in g for k in f[0]})]]; rails = [b for b in boxes if np.ptp(b, axis=0)[0] > 100]; posts = [b for b in boxes if np.ptp(b, axis=0)[2] > 100]
    for b in rails: o = rg.uniform(0, .004); new.append(beam(q, B, (b[0] - (4, 0, 0), b[1] + (4, 0, 0)), 0, lambda f, t, o=o: (.632 + .265 * f, .082 + o + .060 * abs(1 - 2 * t)), rg, 2.2, 12))
    for lo, hi in posts:
        new.append(beam(q, B, (lo, hi), 2, lambda f, t: (.632 + .265 * f, .024 + .050 * abs(1 - 2 * t)), rg, 2.4, 10))
        for a, b in rails:
            z = (a[2] + b[2]) / 2
            for d in (-7.4, 7.4): new.append(beam(q, B, ((lo[0], lo[1], z + d - 1.5), (hi[0], hi[1], z + d + 1.5)), 2, lambda f, t: (iron[0] + .004 * f, iron[1] + .008 * t), rg, .9, 2, .55))
            for y, n in ((lo[1], (0, -1, 0)), (hi[1], (0, 1, 0))): new.append(nail(q, B, ((lo[0] + hi[0]) / 2, y, z), n, 2.1, 1.5, iron))
    q.v, q.n, q.t, q.f = [], [], [], []; [add(q, x) for x in new]; weld(q); return m


def leaf_picture(content):
    """Two leaves as in the old picture, the light one over the dark one, with ribs and veins and a toothed rim."""
    o = np.asarray(mufiles.read(find(os.path.join(content, PLACE), 'au_03.OZT')).convert('RGBA'), float); W, H = 128, 256; a = np.zeros((H, W, 4)); y, x = (np.mgrid[:128, :128] + .5) / 128
    for k in (0, 1):
        part = o[k * 16:k * 16 + 16]; lit = part[part[..., 3] > 110][:, :3]; mean = lit.mean(0); order = lit[np.argsort(lit.sum(1))]; dark, light = order[:len(order) // 4].mean(0), order[-len(order) // 4:].mean(0)
        t = np.clip((x - .04) / .92, 0, 1); s = (y - .5) * 2; rim = .86 * np.sin(np.pi * t ** .8) ** .62 * (1 + .045 * np.sin(t * 52)) ; inside = np.clip((rim - abs(s)) * 22, 0, 1) * (t > 0) * (t < 1); vein = np.exp(-((((t - .55 * abs(s)) * 8.5) % 1 - .5) / .11) ** 2) * (abs(s) > .03); rib = np.exp(-(s / .045) ** 2)
        fold = .5 + .5 * np.sin(((t - .55 * abs(s)) * 8.5) * 2 * np.pi + np.pi / 2); tone = .42 + .30 * (s < 0) * (1 - abs(s)) + .22 * fold - .34 * vein * (1 - rib) + .5 * rib; c = dark + (light - dark) * np.clip(tone, 0, 1.25)[..., None]; c = same_mean(c, inside * 255, mean) if same_mean else c; a[k * 128:k * 128 + 128] = np.dstack([c, inside * 255])
    return Image.fromarray(spread(a).clip(0, 255).round().astype(np.uint8), 'RGBA')


def garland(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object13.bmd')); B = [np.array(b) for b in detail.pose(m)]; leaves = next(q for q in m.meshes if q.file.lower().startswith('au_03')); heads = next(q for q in m.meshes if q.file.lower().startswith('au_01')); rg = np.random.default_rng(13)
    P = space(leaves, B); old = copy.copy(leaves); new, foot = [], []
    for g in pieces(leaves, P):
        uv = {i: np.array(old.t[t][:2]) for f in g for i, t in zip(f[0], f[2])}; ids = list(uv); U = np.array([uv[i] for i in ids]); low = U[:, 1].min() > .3; T = np.c_[U[:, 0], (U[:, 1] - (.46 if low else 0)) / (.54 if low else .47), np.ones(len(ids))]; M = np.linalg.lstsq(T, P[ids], rcond=None)[0]; n = unit(np.cross(M[0], M[1])); way = sum(B[old.n[i][0]][:3, :3] @ old.n[i][2:5] for f in g for i in f[1]); n = n if n @ way > 0 else -n; long, wide = np.linalg.norm(M[0]), np.linalg.norm(M[1]); bend, twist = rg.uniform(.10, .24), rg.normal(0, .06); rows, tex = [], []
        for i in range(6):
            f = i / 5; rows.append([np.array([f, t, 1]) @ M + n * (long * bend * (np.sin(np.pi * f * .9) - .35 * f) + wide * (.16 * abs(2 * t - 1) + twist * (2 * t - 1) * f)) for t in (0, .25, .5, .75, 1)]); tex.append([(.004 + .992 * f, (.5 if low else 0) + .004 + .492 * t) for t in (0, .25, .5, .75, 1)])
        bone = old.v[ids[0]][0]; x = copy.copy(leaves); s = Skin(x, B[bone], bone); s.grid(rows, tex, lambda i, j, p: n); new.append(x); foot.append(np.array([.5, .5, 1]) @ M)
    F = np.array(foot); stems = [k for k in (F[:, 0] < 1e9,)]; leaves.v, leaves.n, leaves.t, leaves.f = [], [], [], []; [add(leaves, x) for x in new]; leaves.file = 'ownarenaleaf.tga'
    order = np.argsort(F[:, 0]); X = F[order]; line = np.array([X[abs(X[:, 0] - x) < 14].mean(0) for x in np.linspace(X[0, 0], X[-1, 0], 26) if (abs(X[:, 0] - x) < 14).any()]); x = copy.copy(leaves); s = Skin(x, B[0], 0); virves.rope(s, line, 1.1, 9, 5, 7., lambda u: 0); x.t = [(.45 + .1 * ((i % 6) / 6), .745 + .012 * np.sin(i)) for i in range(len(x.t))]; add(leaves, x); weld(leaves)
    im = mufiles.read(find(os.path.join(content, PLACE), 'au_01.OZJ')).convert('RGB'); swell(heads, B, relief(im, 1.2, 5., 20.), {None: 1.9}, 4.4, 2); weld(heads); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); mufiles.write(leaf_picture(content), os.path.join(folder, 'ownarenaleaf.ozt'))
    for name, tool in (('Object11', fence), ('Object13', garland)): m = tool(content); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
