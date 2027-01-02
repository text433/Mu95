"""tikli.py <Content> <out Content>: the cobwebs of the Dungeon (Object02, Object53), spun thread by thread.

The picture of a web was 128 x 128 points, so the threads were blurred dots.  The new one has the same middle and as many spokes, and between them
threads that sag, some of them torn.  It is as bright and as thin as before.  The sheets get more folds, so the web hangs in an arc.
New pictures: ownweb.ozt (see-through) and ownweb2.ozj (the one that is added to what is behind it).
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find
PLACE, SIZE, OVER = os.path.join('map', '01-Dungeon', 'objects'), 512, 3
unit = detail.unit


def web(rg):
    """0..1: where a thread is."""
    S = SIZE * OVER; im = Image.new('F', (S, S), 0.); d = ImageDraw.Draw(im); c = np.array([.485, .54]); n = 21; way = np.sort((np.arange(n) + rg.uniform(-.28, .28, n)) * 2 * np.pi / n); ray = np.stack([np.cos(way), np.sin(way)], 1)
    def line(p, w, v): p = [tuple(q * S) for q in p]; d.line(p, fill=float(v), width=max(1, int(round(w * OVER))), joint='curve')
    bend = [rg.normal(0, .020) for _ in way]; at = lambda k, r: c + ray[k] * r + np.array([-ray[k][1], ray[k][0]]) * bend[k] * np.sin(r * 5)
    for k in range(n): line([at(k, r) for r in np.linspace(0, 1.1, 30)], 3.0, rg.uniform(.75, 1.))
    for turn in range(25):                                     # the spiral: every piece hangs between two spokes
        r = .030 + .0215 * turn + .0011 * turn ** 1.55
        for k in range(n):
            if rg.random() < .05 + .30 * (r > .42): continue
            j = (k + 1) % n; a, b = at(k, r * rg.uniform(.985, 1.015)), at(j, (r + .0215 / n) * rg.uniform(.985, 1.015)); t = np.linspace(0, 1, 9)[:, None]; sag = np.linalg.norm(b - a) * rg.uniform(.10, .24); mid = -(ray[k] + ray[j]) / 2
            if rg.random() < .05: b = a + (b - a) * rg.uniform(.2, .5) + np.array([0, rg.uniform(.02, .06)])            # torn, its end hangs
            line(list(a + (b - a) * t + mid * sag * 4 * t * (1 - t)), 1.9, rg.uniform(.35, .8))
    for _ in range(20):                                        # places where it is spun closely
        k = rg.integers(n); j = (k + 1) % n; r0 = rg.uniform(.10, .40); slant = rg.normal(0, .03)
        for i in range(rg.integers(6, 13)):
            r = r0 + i * .0085 + rg.normal(0, .002); a, b = at(k, r), at(j, r + slant); u = np.linspace(0, 1, 7)[:, None]; line(list(a + (b - a) * u - (ray[k] + ray[j]) / 2 * np.linalg.norm(b - a) * rg.uniform(.05, .3) * 4 * u * (1 - u)), 1.5, rg.uniform(.25, .65))
    for _ in range(16): a = c + rg.normal(0, .26, 2); b = a + rg.normal(0, .10, 2); line(list(a + (b - a) * np.linspace(0, 1, 7)[:, None] + np.array([0, .03]) * np.sin(np.pi * np.linspace(0, 1, 7))[:, None]), .9, .35)
    return np.asarray(im.resize((SIZE, SIZE), Image.LANCZOS)).clip(0, 1)


def hang(m, arc):
    """Cuts every sheet in four twice and lets it sag towards its middle."""
    q = m.meshes[0]; B = np.array(detail.pose(m)); P = [B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]; bone = q.v[0][0]; faces = [([tuple(np.round(P[i], 2)) for i in f[0]], [np.array(q.t[t]) for t in f[2]]) for f in q.f]
    for _ in range(3):
        new = []
        for p, t in faces:
            p = [np.array(x) for x in p]; a, b = [(p[i] + p[(i + 1) % 3]) / 2 for i in range(3)], [(t[i] + t[(i + 1) % 3]) / 2 for i in range(3)]; new += [((p[0], a[0], a[2]), (t[0], b[0], b[2])), ((a[0], p[1], a[1]), (b[0], t[1], b[1])), ((a[2], a[1], p[2]), (b[2], b[1], t[2])), ((a[0], a[1], a[2]), (b[0], b[1], b[2]))]
        faces = new
    V, N, T, F, seen = [], [], [], [], {}; R, o = B[bone][:3, :3], B[bone][:3, 3]; n0 = unit(sum(np.cross(p[1] - p[0], p[2] - p[0]) for p, _ in faces)); old = [R @ np.array(n[2:5]) for n in q.n]; n0 = unit(np.mean(old, 0)) if np.linalg.norm(np.mean(old, 0)) > .2 else n0
    for p, t in faces:
        ids = []
        for x, u in zip(p, t):
            k = (*np.round(x, 1), *np.round(u, 3))
            if k not in seen: y = np.array(x) - np.array([0, 0, 1.]) * arc * np.sin(np.pi * np.clip(u[0], 0, 1)) * (.4 + .6 * np.sin(np.pi * np.clip(u[1], 0, 1))); seen[k] = len(V); V.append((bone, 0, *(R.T @ (y - o)))); N.append((bone, 0, *(R.T @ n0), 0, 0)); T.append(tuple(u))
            ids.append(seen[k])
        F.append((tuple(ids),) * 3 + (b'',))
    q.v, q.n, q.t, q.f = V, N, T, F


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); src = os.path.join(content, PLACE); L = web(np.random.default_rng(4))
    o = np.asarray(mufiles.read(find(src, 'cobweb.OZT')).convert('RGBA'), float); top = np.percentile(o[..., 3], 97); c = (o[..., :3] * o[..., 3:]).sum((0, 1)) / o[..., 3].sum(); a = np.concatenate([np.ones((SIZE, SIZE, 1)) * c, L[..., None] * min(255, max(top * 1.5, 190))], 2); mufiles.write(Image.fromarray(a.round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownweb.ozt'))
    j = np.asarray(mufiles.read(find(src, 'cobweb.OZJ')).convert('RGB'), float); peak = np.percentile(j.reshape(-1, 3), 98.5, axis=0) * 1.25; mufiles.write(Image.fromarray((L[..., None] * peak).clip(0, 255).astype(np.uint8), 'RGB'), os.path.join(folder, 'ownweb2.ozj')); print('alpha', top.round(), 'colour', c.round(), 'mean of the added one', j.mean().round(1), (L[..., None] * peak).mean().round(1))
    for name, file in (('Object02', 'ownweb.tga'), ('Object53', 'ownweb2.jpg')):
        m = bmd.load(find(src, name + '.bmd'))
        if name == 'Object02': hang(m, 7.)
        m.meshes[0].file = file; bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
