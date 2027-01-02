"""paparde.py <Content> <out Content>: the ferns of Lorencia (Grass05, Grass06) with fronds of single leaflets.

They stay the game's own plants: every frond keeps its place, length, bend and bone (so it sways as
before) and the picture keeps the mean colour of the original.  New are the curve of the frond (the
original bends in three or four flat steps), its fold along the stem, short young fronds between the
old ones, and the picture ownfern.ozt: two fronds from above, leaflet by leaflet.
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import MAP, find, same_mean, spread
LONG, WIDE, OVER = 512, 256, 3
SEEN = np.array([.93, .93, .93])            # less of its dark foot is seen than in the original
rg = np.random.default_rng(5)


def frond(mean, shade, light):
    """One frond from above, its foot at the bottom: RGBA, 0..255."""
    W, H = WIDE * OVER, LONG * OVER
    im = Image.new('RGBA', (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    bow = rg.normal(0, .012); mid = lambda u: .25 + bow * np.sin(np.pi * u)
    P = lambda x, y: (x * H, (1 - y) * H)                   # both in parts of the length, x 0...5
    half = lambda u: .238 * np.clip((u - .045) / .17, 0, 1) ** .6 * np.clip((1.02 - u) / .62, 0, 1) ** .72
    def leaf(x, y, a, l, wide, side, u):
        """A side leaf: a row of teeth on both sides of its own stem."""
        n = max(int(l / .0092), 3); dx, dy = np.cos(a), np.sin(a); droop = -.16 * l
        line = [(x + dx * l * t, y + dy * l * t + droop * t * t) for t in np.linspace(0, 1, n + 1)]
        own = rg.uniform(.80, 1.20)
        for k in range(n + 1):
            t = k / n; w = wide * (1 - t ** 2.2) ** .75 * (.55 + .45 * min(t * 5, 1)) + .0015
            for s in (1, -1):
                b = a + s * np.radians(62 - 30 * t); q = line[k]; s1 = w * rg.uniform(.88, 1.10)
                tip = (q[0] + np.cos(b) * s1, q[1] + np.sin(b) * s1); r = l / n * .62; nx, ny = np.cos(a) * r, np.sin(a) * r
                # lighter at the tips and on the left side, as in the original; every tooth a little different
                far = np.clip(.10 + .62 * t + .28 * u + (.16 if side < 0 else -.14) + (.10 if s > 0 else -.08) + rg.normal(0, .09), 0, 1.1)
                c = (shade + (light - shade) * far) * own * rg.uniform(.9, 1.1)
                m1 = ((q[0] + tip[0]) / 2, (q[1] + tip[1]) / 2)
                d.polygon([P(q[0] - nx, q[1] - ny), P(m1[0] - nx * 1.05, m1[1] - ny * 1.05), P(*tip), P(m1[0] + nx * .95, m1[1] + ny * .95), P(q[0] + nx, q[1] + ny)], fill=(*np.clip(c, 0, 255).astype(int), 255))
        vein = np.clip((shade * .55 + light * .62) * own, 0, 255).astype(int)
        d.line([P(*q) for q in line[:-1]], fill=(*vein, 255), width=max(int(.0026 * H), 1))
    at = []
    u = .055
    while u < .985:
        for side in (1, -1): at.append((u + rg.uniform(-.004, .004) + (.012 if side > 0 else 0), side))
        u += .034 - .016 * u
    for u, side in at:                                      # the lower ones lie below
        l = half(u) * rg.uniform(.93, 1.05); tilt = np.radians(18 + 34 * u + rg.normal(0, 2.5))
        if l < .012: continue
        leaf(mid(u), u, tilt if side > 0 else np.pi - tilt, l / np.cos(tilt) * .96, .0195 * (1 - .45 * u) * (.7 + .3 * l / .238), side, u)
    stem = [(mid(t), t) for t in np.linspace(0, .97, 30)]
    for k in range(29):
        t = k / 29; d.line([P(*stem[k]), P(*stem[k + 1])], fill=(*np.clip(mean * (.72 + .35 * t), 0, 255).astype(int), 255), width=int((.0125 * (1 - t) ** .8 + .003) * H))
        x, y = stem[k]; x1, y1 = stem[k + 1]; d.line([P(x - .002 * (1 - t), y), P(x1 - .002 * (1 - t), y1)], fill=(*np.clip(light * (.8 + .2 * t), 0, 255).astype(int), 255), width=max(int((.0035 * (1 - t) + .0012) * H), 1))
    return np.asarray(im.resize((WIDE, LONG), Image.LANCZOS), float)


def picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'tree_09.OZT')).convert('RGBA'), float)
    lit = o[o[..., 3] > 100][:, :3]; mean = lit.mean(0); order = lit[np.argsort(lit @ (.299, .587, .114))]; n = len(lit)
    tones = order[:n // 4].mean(0), order[-n // 4:].mean(0)
    a = np.concatenate([frond(mean, *tones), frond(mean, *tones)], 1)
    a[..., :3] *= (.45 + .55 * np.clip(np.linspace(1, 0, LONG) / .3, 0, 1))[:, None, None]       # dark at the foot
    a[..., :3] = np.clip(same_mean(a[..., :3], a[..., 3], mean) * SEEN, 0, 255)
    a[..., 3] = np.clip(a[..., 3] * 1.2, 0, 255)
    return spread(a)


def curve(K, t):
    """Catmull-Rom through the rows of K at t (0 .. rows - 1)."""
    i = min(int(t), len(K) - 2); f = t - i; g = lambda j: K[j] if 0 <= j < len(K) else 2 * K[0] - K[1] if j < 0 else 2 * K[-1] - K[-2]
    a, b, c, e = g(i - 1), g(i), g(i + 1), g(i + 2)
    return .5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - e) * f * f + (3 * b - a - 3 * c + e) * f ** 3)


def make(content, name):
    folder = os.path.join(content, MAP)
    m = bmd.load(find(folder, name + '.bmd')); B = detail.pose(m); q = m.meshes[0]
    at = lambda v: B[v[0]][:3] @ [*v[2:5], 1]
    way, uv, near = {}, {}, {}
    for f in q.f:
        for v, n, t in zip(*f[:3]): way[v] = B[q.n[n][0]][:3, :3] @ q.n[n][2:5]; uv[v] = q.t[t]
        for v in f[0]: near.setdefault(v, set()).update(f[0])
    seen, parts = set(), []                                 # the fronds
    for v in sorted(near):
        if v in seen: continue
        todo, part = [v], []
        while todo:
            k = todo.pop()
            if k in seen: continue
            seen.add(k); part.append(k); todo += near[k]
        parts.append(part)
    V, N, T, F = [], [], [], []
    def strip(left, right, light, bone, steps, fold):
        """A frond along its two edges (rows of points), folded at the stem."""
        which = rg.integers(2); flip = rg.random() < .5; base = len(V); R, o = B[bone][:3, :3], B[bone][:3, 3]; rows = len(left) - 1
        for j in range(steps + 1):
            t = rows * j / steps; a, b, l = curve(left, t), curve(right, t), detail.unit(curve(light, t)); side = detail.unit(b - a)
            ahead = curve((left + right) / 2, min(t + .05, rows)) - curve((left + right) / 2, max(t - .05, 0)); up = detail.unit(np.cross(side, ahead)); up = up if up @ l > 0 else -up
            drop = fold * np.linalg.norm(b - a) * (.4 + .6 * np.sin(np.pi * min(j / steps, .9)))
            for w, p in ((-1, a - up * drop), (0, (a + b) / 2 + up * drop * .5), (1, b - up * drop)):
                V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ detail.unit(l + side * w * .22)), 0, 0))
                x = (w + 1) / 2; x = 1 - x if flip else x
                T.append((which * .5 + .003 + .494 * x, .998 - .996 * j / steps))
        for j in range(steps):
            for i in range(2):
                k = base + j * 3 + i
                for t in ((k, k + 1, k + 4), (k, k + 4, k + 3)):
                    x, y, z = (B[bone][:3] @ [*V[c][2:5], 1] for c in t)
                    F.append((t if np.cross(y - x, z - x) @ (B[bone][:3, :3] @ N[t[0]][2:5]) > 0 else t[::-1],) * 3 + (b'',))
    plants = {}
    for part in parts:
        rows = sorted({round(float(uv[v][1]), 2) for v in part}, reverse=True)
        pick = lambda r, s: next(v for v in part if round(float(uv[v][1]), 2) == r and (uv[v][0] > .5) == s)
        ids = [(pick(r, False), pick(r, True)) for r in rows]
        left, right = (np.array([at(q.v[i[k]]) for i in ids]) for k in (0, 1)); light = np.array([way[i[0]] + way[i[1]] for i in ids])
        bone = q.v[part[0]][0]
        strip(left, right, light, bone, 2 * (len(rows) - 1), .13)
        foot = (left[0] + right[0]) / 2; tip = (left[-1] + right[-1]) / 2
        key = next((k for k in plants if np.hypot(*(np.array(k) - foot[:2])) < 45), tuple(foot[:2]))
        plants.setdefault(key, []).append((foot, tip, np.linalg.norm(np.diff((left + right) / 2, axis=0), axis=1).sum(), np.linalg.norm(right - left, axis=1).mean(), ((left + right) / 2)[:, 2].max(), bone))
    for fronds in plants.values():                          # young fronds in the gaps
        foot = np.mean([f[0] for f in fronds], 0); turn = sorted(np.arctan2(*(f[1] - f[0])[1::-1]) for f in fronds); size = np.mean([f[2] for f in fronds]); wide = np.mean([f[3] for f in fronds]); high = np.mean([f[4] for f in fronds]) - foot[2]
        for k, a in enumerate(turn):
            gap = (turn[(k + 1) % len(turn)] - a) % (2 * np.pi) or 2 * np.pi
            for part in ((.5,) if gap < 2.2 else (.33, .67)):
                b = a + gap * part + rg.normal(0, .08); g = rg.uniform(.52, .74); out = np.array([np.cos(b), np.sin(b), 0]); side = np.array([-out[1], out[0], 0]) * wide * .40 * g / .6; up = np.array([0, 0, 1.])
                mid = np.array([foot + out * size * g * r + up * high * g * h for r, h in ((.02, 0), (.16, .72), (.40, 1.04), (.66, .80), (.86, .34))])
                strip(mid - side, mid + side, np.array([up * .8 + out * .1, up + out * .2, up + out * .3, up + out * .4, up + out * .5]), fronds[0][5], 5, .13)
    q.v, q.n, q.t, q.f, q.file = V, N, T, F, 'ownfern.tga'
    return m, len(plants), len(parts)


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    mufiles.write(Image.fromarray(picture(os.path.join(content, MAP)).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownfern.ozt'))
    for name in ('Grass05', 'Grass06'):
        m, plants, fronds = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd'))
        print(name, plants, 'plants', fronds, 'fronds ->', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
