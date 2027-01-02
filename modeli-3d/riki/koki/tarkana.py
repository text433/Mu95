"""tarkana.py <Content> <out Content>: the plants of Tarkan: the dry horns (Object07) and the two ferns (Object27, Object31), its dead trees (Object32, Object33, Object47) and its layered
cliff (Object41).

The horns were painted on crossed cards; now each of them is a round horn that bends and narrows to its tip where the painting had it.  A frond was a flat
card bent in three places; now it bends softly, hangs on both sides of its stem and has all its leaflets.  The dead trees get a round,
knotty trunk and real boughs with twigs, like those of Lorencia (nokaltis.py).  Everything stays on its bones and keeps the
colours of the old pictures.  New pictures: owntarkanhorn.ozj, owntarkanfern.ozt and owntarkanfern2.ozt.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find, same_mean, spread
from apali import pieces
from celms import Skin
from jura import Sheet, kelp
from muskuli import add
from nokaltis import wood
from pilsmuri import carved
from paparde import frond, LONG
from zimes import smooth
import copy
PLACE = os.path.join('map', '08-Tarkan', 'objects')
unit = detail.unit
rg = np.random.default_rng(8)
# the painted horns: across, down, half the width
HORNS = [[(.24, 1.0, .13), (.18, .80, .125), (.17, .62, .10), (.22, .46, .065), (.28, .36, .03), (.32, .27, .004)], [(.42, 1.0, .17), (.40, .82, .155), (.48, .65, .125), (.60, .50, .10), (.655, .34, .065), (.625, .18, .03), (.56, .05, .004)], [(.50, .94, .10), (.60, .78, .075), (.71, .67, .05), (.79, .60, .025), (.855, .53, .004)]]


def horns(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object07.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); new = None
    for faces in pieces(q, P):
        sheet = Sheet(q, P, faces); ids = sorted({i for f in faces for i in f[0]}); lo, hi = P[ids][:, 2].min(), P[ids][:, 2].max(); bones = {}
        for i in ids: bones.setdefault(q.v[i][0], []).append(P[i][2])
        level = sorted((np.mean(z), b) for b, z in bones.items()); wide = max(np.linalg.norm(P[a] - P[b]) for a in ids for b in ids if abs(P[a][2] - P[b][2]) < .5)
        for h in HORNS:
            h = np.array(h); p, w = zip(*(sheet.at(u, v) for u, v, _ in h)); p = np.array(p); p += w[0] * np.linspace(0, 1, len(h))[:, None] ** 1.5 * rg.normal(0, 7) + w[0] * rg.normal(0, 1.5); n = 2 * len(h) - 1; line = smooth(p, n); r = np.interp(np.linspace(0, len(h) - 1, n), range(len(h)), h[:, 2]) * wide * .80; x = copy.deepcopy(q); s = Skin(x, np.eye(4), 0); along = np.gradient(line, axis=0); a = np.arange(8) / 7 * 2 * np.pi; rows, tex = [], []; v0 = rg.random()
            for i in range(n): d = unit(along[i]); f = unit(w[0] - d * (w[0] @ d)); e = np.cross(d, f); rows.append(line[i] + r[i] * (np.cos(a)[:, None] * e + np.sin(a)[:, None] * f * .62)); tex.append(np.c_[.5 - .48 * np.cos(a / 2), np.full(8, .99 - .98 * i / (n - 1))])
            s.grid(rows, tex, lambda i, j, p: p - line[i] + (unit(along[-1]) * .2 if i == n - 1 else 0))
            for k, (_, _, *c) in enumerate(x.v):           # back onto the bones of the card, by height
                b = min(level, key=lambda l: abs(l[0] - c[2]))[1]; R, o = B[b][:3, :3], B[b][:3, 3]; x.v[k] = (b, 0, *(R.T @ (np.array(c) - o))); N = np.array(x.n[k][2:5]); x.n[k] = (b, 0, *(R.T @ unit(N + [0, 0, .45])), 0, 0)
            if new is None: new = x
            else: add(new, x)
    q.v, q.n, q.t, q.f, q.file = new.v, new.n, new.t, new.f, 'owntarkanhorn.jpg'; return m


def fern(content, name, file): m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); kelp(m.meshes[0], np.array(detail.pose(m)), file, -.16, .03); return m


def horn_picture(content):
    o = np.asarray(mufiles.read(find(os.path.join(content, PLACE), 'Df.OZT')).convert('RGBA'), float); S = (256, 64); px = o[o[..., 3] > 200][:, :3]; row = np.array([o[i][o[i][:, 3] > 200][:, :3].mean(0) if (o[i][:, 3] > 200).any() else [np.nan] * 3 for i in range(len(o))]); ok = ~np.isnan(row[:, 0]); base = np.array([np.interp((np.arange(S[0]) + .5) / S[0] * len(o), np.flatnonzero(ok), np.convolve(np.pad(row[ok, i], 5, mode='edge'), np.ones(11) / 11, 'valid')) for i in range(3)]).T
    n = lambda a, b: np.asarray(Image.fromarray((rg.random((a, b)) * 255).astype(np.uint8)).resize(S[::-1], Image.BICUBIC), float) / 255; ring = .5 + .5 * np.sin(np.arange(S[0])[:, None] / S[0] * 150 + 5 * n(12, 4)); k = .70 + .30 * n(40, 14) + .22 * n(110, 40) + .16 * ring; a = base[:, None] * k[..., None]; return np.clip(a * (px.mean() / a.mean()), 0, 255)


def fern_picture(content, name):
    """The colours go from the foot to the tip as in the old picture."""
    o = np.asarray(mufiles.read(find(os.path.join(content, PLACE), name)).convert('RGBA'), float); c = o[..., 3] > 110; lit = o[c][:, :3]; mean = lit.mean(0); order = lit[np.argsort(lit.mean(1))]; n = len(lit); a = frond(mean, order[:n // 4].mean(0), order[-n // 4:].mean(0)); row = np.array([o[i][c[i]][:, :3].mean(0) if c[i].any() else mean for i in range(len(o))]); row = np.array([np.convolve(np.pad(row[:, i], 6, mode='edge'), np.ones(13) / 13, 'valid') for i in range(3)]).T; tone = np.array([np.interp((np.arange(LONG) + .5) / LONG * len(o), np.arange(len(o)), row[:, i]) for i in range(3)]).T
    a[..., :3] *= (tone / mean)[:, None]; a[..., :3] = same_mean(a[..., :3], a[..., 3], mean); a[..., 3] = np.clip(a[..., 3] * 1.2, 0, 255); return spread(a)


def tree(content, name): m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); wood(m.meshes[0], np.array(detail.pose(m)[0]), name); return m


def cliff(content):
    """The light layers stand out over the dark cracks."""
    m = bmd.load(find(os.path.join(content, PLACE), 'Object41.bmd')); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]; carved(content, m.meshes[0], B, 26., 5, 21., lambda c, wide: np.clip(.5 + (wide(c.mean(2), 1.1) - wide(c.mean(2), 9.)) / 75, 0, 1), 0, PLACE); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); put = lambda a, mode, name: mufiles.write(Image.fromarray(a.round().astype(np.uint8), mode), os.path.join(folder, name))
    put(horn_picture(content), 'RGB', 'owntarkanhorn.ozj'); put(fern_picture(content, 'test15.OZT'), 'RGBA', 'owntarkanfern.ozt'); put(fern_picture(content, 'test1.OZT'), 'RGBA', 'owntarkanfern2.ozt')
    for name, how in (('Object07', horns), *((n, lambda c, n=n: tree(c, n)) for n in ('Object32', 'Object33', 'Object47')), ('Object41', cliff), ('Object27', lambda c: fern(c, 'Object27', 'owntarkanfern.tga')), ('Object31', lambda c: fern(c, 'Object31', 'owntarkanfern2.tga'))):
        m = how(content); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
