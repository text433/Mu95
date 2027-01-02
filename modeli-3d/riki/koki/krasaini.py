"""krasaini.py <Content> <out Content>: the tree in blossom (Tree12) and the autumn tree (Tree13) of Lorencia.

Made as the oaks in ozols.py: every clump stays at its place, on its bone and in its colours, but it is
drawn flower by flower with green leaves between them, or leaf by leaf in the colours of autumn.  The
trunk is round and the bare ends of the boughs, which were thorns, fork into twigs.
New pictures: ownbloom.ozt and ownautumn.ozt.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles, ozols
from celms import Skin
from ozols import MAP, OVER, POLYS, SHADOWS, blur, find
rg = ozols.rg
unit = detail.unit
GREEN = np.array([62, 118, 50.])
PETAL = [(0, 0), (.10, .10), (.25, .34), (.27, .62), (.16, .86), (.05, .93), (0, .86)]


def blossoms(mask, colour, count, px, grow):
    """Like ozols.leaves, with flowers of five petals over green leaves."""
    n = len(mask); im = Image.new('RGBA', (n * OVER, n * OVER), (0, 0, 0, 0)); ys, xs = np.nonzero(mask > .5); soft = blur(mask * 255, px * .7) / 255; gaps = blur(rg.uniform(0, 255, mask.shape), px * .5); gaps = (gaps - gaps.mean()) / gaps.std()
    flat = lambda c: tuple(int(q) for q in np.clip(c, 0, 255))
    for i in range(count):
        near = i / count; k = rg.integers(len(xs)); x, y = xs[k] + rg.random(), ys[k] + rg.random()
        if soft[int(y), int(x)] < .40 or gaps[int(y), int(x)] > .95: continue
        at = np.array([x, y]); leaf = rg.random() < .42 - .24 * near; size = px * rg.uniform(.8, 1.2) * grow; turn = rg.uniform(0, 6.28); tone = .36 + .80 * near; o = np.array([.10, .20]) * size
        if leaf:
            d = np.array([np.cos(turn), np.sin(turn)]); p = np.array([-d[1], d[0]]); size *= 1.05; half = lambda s: [tuple((at + d * size * (v - .5) + p * size * u * s * .9) * OVER) for u, v in ozols.OUTLINE]
            SHADOWS.append((i, [tuple(np.array(q) + o * OVER) for q in half(1) + half(-1)[::-1]]))
            for s in (1, -1): POLYS.append((i, half(s), flat(GREEN * rg.uniform(.8, 1.25) * tone * (1.12 if (p * s) @ (-.45, -.89) > 0 else .86))))
            continue
        c = colour[min(int(y), n - 1), min(int(x), n - 1)]; squash = rg.uniform(.62, 1.); tilt = rg.uniform(0, 3.14); ct, st = np.cos(tilt), np.sin(tilt); R = np.array([[ct, -st], [st, ct]]); put = lambda q: tuple((at + R @ (np.array([1, squash]) * (R.T @ q))) * OVER); shade = []
        for j in range(5):
            a = turn + j * 1.2566 + rg.normal(0, .07); d = np.array([np.cos(a), np.sin(a)]); p = np.array([-d[1], d[0]]); l = size * .56 * rg.uniform(.9, 1.1)
            whole = [put(d * l * v + p * l * u * 1.25) for u, v in PETAL] + [put(d * l * v - p * l * u * 1.25) for u, v in PETAL[::-1]]; shade += whole
            light = tone * (.92 + .16 * (d @ (-.45, -.89))); POLYS.append((i, whole, flat(c * light))); POLYS.append((i, [put(d * l * v * .55 + p * l * u * .6) for u, v in PETAL] + [put(d * l * v * .55 - p * l * u * .6) for u, v in PETAL[::-1]], flat(c * light * (.90, .70, .84))))
        SHADOWS.append((i, [put(size * .5 * np.array([np.cos(a), np.sin(a)]) + o) for a in np.arange(12) / 12 * 6.283])); POLYS.append((i, [put(size * .075 * np.array([np.cos(a), np.sin(a)])) for a in np.arange(8) / 8 * 6.283], flat(np.array([150, 128, 62.]) * tone)))
    return im


def autumn(mask, colour, count, px, grow):
    """ozols.leaves, every leaf in a colour of its own: yellow, orange, russet or brown."""
    hues = np.array([(1.22, 1.16, .74), (1.20, .98, .70), (1.16, .80, .62), (.88, .90, .86), (1.05, 1.02, .9)]); cell = hues[rg.integers(len(hues), size=(len(mask) // 3 + 1, len(mask) // 3 + 1))]
    im = ozols.leaves(mask, colour * np.kron(cell, np.ones((3, 3, 1)))[:len(mask), :len(mask)], count, px, grow)
    POLYS[:] = [(i, p, tuple(int(min(q * (1.5 - .5 * min(i / count * 1.6, 1)), 255)) for q in c)) for i, p, c in POLYS]; return im       # not so dark between them


def twigs(m, B, old, count=0):
    """Twigs on the bare ends of the boughs; old = places, bones and faces of the trunk before it was rounded."""
    P, bones, F = old; q = next(x for x in m.meshes if not x.file.endswith('.tga')); skin = Skin.__new__(Skin); skin.q = q; key = {}; same = [key.setdefault(tuple(np.round(p, 1)), len(key)) for p in P]; near = {}; place = {}; bone = {}
    for i, s in enumerate(same): place[s] = P[i]; bone[s] = bones[i]
    for f in F:
        for k in f: near.setdefault(same[k], set()).update(same[w] for w in f)
    for k, others in near.items():
        d = np.array([place[k] - place[o] for o in others if o != k]); l = np.linalg.norm(d, axis=1); way = (d / l[:, None]).mean(0)
        if np.linalg.norm(way) < .93 or l.min() < 12 or place[k][2] < 40: continue
        tip, root = place[k], place[k] - d.mean(0); d = tip - root; L = np.linalg.norm(d); d = d / L; w = unit(np.cross(d, (.2, .1, 1))); w2 = np.cross(d, w); turn = rg.uniform(0, 6.28); skin.bone = bone[k]; skin.R, skin.o = B[bone[k]][:3, :3], B[bone[k]][:3, 3]
        for i in range(2 + (L > 40)):
            f = .25 + .6 * i / 2 + rg.uniform(0, .1); a = turn + i * 2.4; away = w * np.cos(a) + w2 * np.sin(a); go = unit(d + away * rg.uniform(.6, 1.) + np.array([0, 0, rg.uniform(0, .3)])); l = np.clip(L * rg.uniform(.45, .7) * (1.25 - f), 12, 48); at = root + d * L * f; mid = at + go * l * .5 + away * l * .06; u = rg.random()
            skin.limb([at, mid, at + go * l], [1.5, 1., .1], 3, (u, u + .2), (0, l / 90)); g = unit(go + np.cross(go, away) * .8); skin.limb([mid, mid + g * l * .42], [.8, .1], 3, (u, u + .2), (0, l / 180)); count += 2
    return count


def make(content, name, leaf):
    o = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = [np.array(b) for b in detail.pose(o)]; t = next(x for x in o.meshes if not x.file.lower().endswith('.tga')); old = [np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in t.v]), [v[0] for v in t.v], [f[0][:3] for f in t.f]]
    m = ozols.make(content, name, leaf, None); print('twigs', twigs(m, B, old)); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; source = os.path.join(content, MAP); folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name, leaf, old, how in (('Tree12', 'ownbloom', 'tree_04.OZT', dict(vary=.25, size=.078, draw=blossoms, count=1000)), ('Tree13', 'ownautumn', 'tree_05.OZT', dict(vary=.8, size=.088, draw=autumn, count=620))):
        m = make(content, name, leaf + '.tga'); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
        a = ozols.leaf_picture(source, old, **how); w = np.maximum(a[..., 3:], 2.); half = lambda v: (v[::2, ::2] + v[1::2, ::2] + v[::2, 1::2] + v[1::2, 1::2]) / 4; a = np.concatenate([half(a[..., :3] * w) / half(w), half(a[..., 3:])], 2)       # few of these trees: half the size is enough
        mufiles.write(Image.fromarray(a.round().astype(np.uint8), 'RGBA'), os.path.join(folder, leaf + '.ozt'))
