"""noria.py <Content> <out Content>: the ferns (Object06), the big leaves (Object08) and the white buds on their stalks (Object02) of Noria.

Every frond keeps its place, its bend and its fold; the old one was four flat steps with a picture 30 points wide.  The leaflets are drawn as for
the ferns of Lorencia (paparde.py), in the fresh green of Noria.  The plant has no more triangles than before.
New picture: ownnoriafern.ozt, two fronds from above.

The big leaf keeps its form, but it bends smoothly, its rim is waved, its stem is round, and the picture shows a midrib with side veins and
the fine net between them; the old one was 32 x 64 points.  New picture: ownnorialeaf.ozt, the strip at its right is the stem.

The stalks bend in an arc instead of two sharp knees, and the bud on each has five petals (ownnoriabud.ozj) instead of eight flat sides.  There are
2336 of them on the map, so they stay light.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find, same_mean, spread
from paparde import frond, curve, LONG, WIDE
from apali import pieces
PLACE = os.path.join('map', '03-Noria', 'objects')
unit = detail.unit
rg = np.random.default_rng(6)


def picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'flower03.OZT')).convert('RGBA'), float); o = o[:, int(o.shape[1] * .5):]      # the other half shows a bud
    lit = o[o[..., 3] > 100][:, :3]; mean = lit.mean(0); order = lit[np.argsort(lit @ (.299, .587, .114))]; n = len(lit); tones = order[:n // 4].mean(0), order[-n // 5:].mean(0) * 1.15
    a = np.concatenate([frond(mean, *tones), frond(mean, *tones)], 1); a[..., :3] *= (.5 + .5 * np.clip(np.linspace(1, 0, LONG) / .3, 0, 1))[:, None, None]
    a[..., :3] = same_mean(a[..., :3], a[..., 3], mean); a[..., 3] = np.clip(a[..., 3] * 1.2, 0, 255); return spread(a)


def make(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object06.bmd')); B = np.array(detail.pose(m)); q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); way, uv = {}, {}
    for f in q.f:
        for v, n, t in zip(*f[:3]): way[v] = B[q.n[n][0]][:3, :3] @ q.n[n][2:5]; uv[v] = q.t[t]
    V, N, T, F = [], [], [], []
    for faces in pieces(q, P):
        ids = sorted({i for f in faces for i in f[0]}); rows = sorted({round(float(uv[i][1]), 1) for i in ids}, reverse=True); g = [sorted((i for i in ids if round(float(uv[i][1]), 1) == r), key=lambda i: uv[i][0]) for r in rows]; g = [[r[0], r[len(r) // 2], r[-1]] for r in g]
        G = np.array([[P[i] for i in r] for r in g]); L = np.array([[way[i] for i in r] for r in g]); bone = q.v[ids[0]][0]; R, o = B[bone][:3, :3], B[bone][:3, 3]; steps = 2 * (len(rows) - 1); which, flip, base = rg.integers(2), rg.random() < .5, len(V)
        for j in range(steps + 1):
            t = (len(rows) - 1) * j / steps
            for w in range(3):
                x = (1 - w / 2) if flip else w / 2; V.append((bone, 0, *(R.T @ (curve(G[:, w], t) - o)))); N.append((bone, 0, *(R.T @ unit(curve(L[:, w], t))), 0, 0)); T.append((which * .5 + .003 + .494 * x, .998 - .996 * j / steps))
        want = np.sign(sum(np.cross(P[f[0][1]] - P[f[0][0]], P[f[0][2]] - P[f[0][0]]) @ (way[f[0][0]]) for f in faces))
        for j in range(steps):
            for i in range(2):
                k = base + j * 3 + i
                for t in ((k, k + 1, k + 4), (k, k + 4, k + 3)):
                    x, y, z = (B[bone][:3] @ [*V[c][2:5], 1] for c in t); F.append((t if np.cross(y - x, z - x) @ (R @ N[t[0]][2:5]) * want > 0 else t[::-1],) * 3 + (b'',))
    q.v, q.n, q.t, q.f, q.file = V, N, T, F, 'ownnoriafern.tga'
    return m


def leaf_picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'flower3.OZJ')).convert('RGB'), float); flat = o.reshape(-1, 3); mean = flat.mean(0); order = flat[np.argsort(flat @ (.299, .587, .114))]; n = len(flat); dark, light = order[:n // 8].mean(0), order[-n // 10:].mean(0)
    W, H = 512, 512; t = ((np.arange(H) + .5) / H)[:, None]; x = ((np.arange(W) + .5) / (W * .875))[None] * 2 - 1; ax = np.abs(x); up = 1 - t             # up: 0 at the tip, 1 at the stem
    low = np.asarray(Image.fromarray((rg.random((9, 9)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), float) / 255; mid = np.asarray(Image.fromarray((rg.random((60, 60)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), float) / 255
    q = (up + .42 * ax ** 1.15 * (1 - .25 * up) + .012 * (low - .5)) * 7.2; f = q % 1 - .5; near = np.exp(-(f / (.055 - .03 * ax)) ** 2); under = np.exp(-((f + .11) / .09) ** 2); rib = np.exp(-(x / (.018 + .030 * up)) ** 2); shade = np.exp(-((x + .075) / .05) ** 2)
    cell = 12; gy, gx = np.mgrid[:H, :W]; spot = rg.random((H // cell + 3, W // cell + 3, 2)); d = np.full((2, H, W), 1e9)          # the fine net: the rims between scattered points
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            a, b = gy // cell + i, gx // cell + j; e = np.hypot((a + spot[a + 1, b + 1, 0]) * cell - gy, (b + spot[a + 1, b + 1, 1]) * cell - gx); d = np.sort(np.concatenate([d, e[None]]), 0)[:2]
    net = np.clip(1 - (d[1] - d[0]) / 2.2, 0, 1)
    k = .46 + .16 * low + .10 * mid + .22 * (1 - np.abs(f) * 2) ** .5 * .5 - .16 * under + .10 * net - .34 * shade + .07 * (x < 0) - .10 * ax ** 4; a = dark + (light - dark) * np.clip(k, 0, 1)[..., None]
    for m, c, s in ((near * (.75 - .35 * ax), light * 1.12, 1), (rib, light * 1.2, .9)): m = np.clip(m * s, 0, 1)[..., None]; a = a * (1 - m) + c * m
    a = same_mean(a, np.full((H, W), 255.), mean); rim = 1 - .030 * (1 + np.cos(q * 6.283 + 2.6)) - .012 * (1 + np.cos(up * 190)) ; al = np.clip((rim - ax) * W * .44 + .5, 0, 1) * 255
    c0 = int(W * .895); g = ((np.arange(W - c0) + .5) / (W - c0))[None] * 2 * np.pi; line = .5 + .5 * np.cos(g * 7 + 2 * low[:, c0:]); stem = (mean * .55 + light * .45) * (.72 + .25 * line + .12 * mid[:, c0:] - .1)[..., None]; a[:, c0:] = stem; al[:, c0:] = 255; al[:, int(W * .878):c0] = 0
    return spread(np.concatenate([np.clip(a, 0, 255), al[..., None]], -1))


def leaf(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object08.bmd')); B = np.array(detail.pose(m)); q = m.meshes[0]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); way = np.zeros_like(P)
    for f in q.f:
        for v, n in zip(*f[:2]): way[v] += B[q.n[n][0]][:3, :3] @ q.n[n][2:5]
    way = unit(way); bone = q.v[0][0]; R, o = B[bone][:3, :3], B[bone][:3, 3]; V, N, T, F = [], [], [], []
    def point(p, n, u, v): V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ unit(n)), 0, 0)); T.append((u, v))
    def face(t, out):
        x, y, z = (B[bone][:3] @ [*V[c][2:5], 1] for c in t); F.append((t if np.cross(y - x, z - x) @ out > 0 else t[::-1],) * 3 + (b'',))
    rows = [[12, 12, 12], [9, 10, 11], [6, 7, 8], [1, 2, 4], [0, 3, 5]]; G = P[rows]; L = way[[1, 2, 4, 6, 8]].mean(0); L = unit(L if L[2] > 0 else -L); steps, across = 9, 6
    for j in range(steps + 1):
        t = 4 * j / steps; a, b, c = (curve(G[:, k], t) for k in range(3)); ahead = curve(G[:, 1], min(t + .1, 4)) - curve(G[:, 1], max(t - .1, 0))
        for i in range(across + 1):
            w = i / across * 2 - 1; side = a if w < 0 else c; s = abs(w); p = b + (side - b) * s + (b - side) * [0, 0, 1] * .16 * np.sin(np.pi * s) - L * 1.6 * s * s * (1 + np.cos(j * 2.3 + (w > 0) * 1.3)) * min(j, 3) / 3; tilt = unit(np.cross(side - b, ahead)) if j else L; tilt = tilt if tilt @ L > 0 else -tilt
            tilt = unit(tilt + L * 3.2); point(p, tilt, .002 + .871 * (w + 1) / 2, .997 - .994 * j / steps)
    for j in range(steps):
        for i in range(across):
            k = j * (across + 1) + i
            for t in ((k, k + 1, k + across + 2), (k, k + across + 2, k + across + 1)):
                if len({tuple(np.round(V[c][2:5], 3)) for c in t}) == 3: face(t, L)
    line = np.array([P[12] * .15 + P[10] * .85 - L * 1.2, P[7] - L * 2.2, P[2] - L * 3.2, P[3] - L * 4, P[16:19].mean(0) - L * 1.5, P[16:19].mean(0) * .45 + P[19:22].mean(0) * .55 + [0, 4., 0], P[19:22].mean(0) - [0, 0, 2.]]); wide = np.array([.35, .8, 1.2, 1.6, 1.9, 2.0, 2.3]); base = len(V); n = 9; sides = 5
    for j in range(n + 1):                                   # the stem, from under the leaf to the ground
        t = (len(line) - 1) * j / n; c = curve(line, t); d = unit(curve(line, min(t + .1, len(line) - 1)) - curve(line, max(t - .1, 0))); e = unit(np.cross(d, [1, 0, 0])); g = np.cross(d, e); w = np.interp(t, range(len(wide)), wide)
        for i in range(sides + 1): a = 2 * np.pi * i / sides; r = e * np.cos(a) + g * np.sin(a); point(c + r * w, r, .905 + .09 * i / sides, .02 + .96 * j / n)
    for j in range(n):
        for i in range(sides):
            k = base + j * (sides + 1) + i; out = B[bone][:3, :3] @ (np.array(N[k][2:5]) + N[k + 1][2:5])
            for t in ((k, k + 1, k + sides + 2), (k, k + sides + 2, k + sides + 1)): face(t, out)
    q.v, q.n, q.t, q.f, q.file = V, N, T, F, 'ownnorialeaf.tga'
    return m


def bud_picture(folder):
    tone = np.asarray(mufiles.read(find(folder, 'filling_up02.OZJ')).convert('RGB'), float).reshape(-1, 3).mean(0); W, H = 160, 64; x = (np.arange(W) + .5)[None] / 32 % 1 * 2 - 1; t = (np.arange(H) + .5)[:, None] / H        # five petals round the bud, t: 0 at its tip
    wide = np.clip(.30 + 1.1 * t, 0, 1); rim = np.exp(-((np.abs(x) - wide) / .10) ** 2); lines = .5 + .5 * np.cos(x / wide * 5 * np.pi); k = 1.08 - .42 * rim - .30 * (np.abs(x) > wide) + .07 * lines - .10 * np.abs(x) - .28 * np.clip((t - .72) / .28, 0, 1)
    green = np.clip((t - .74) / .22, 0, 1)[..., None] * .55 * np.ones((1, W, 1)); a = tone * k[..., None]; a = a * (1 - green) + np.array([96., 122., 58.]) * green
    return np.clip(a * (tone.mean() / a.mean()), 0, 255)


def stalks(content):
    m = bmd.load(find(os.path.join(content, PLACE), 'Object02.bmd')); B = np.array(detail.pose(m)); q, h = m.meshes; at = lambda w: np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in w.v]); P, Q = at(q), at(h); uv = {v: q.t[t] for f in q.f for v, t in zip(f[0], f[2])}
    def build(w, rings, bone, tex):
        """Rings of points from the bottom to the top, normals outward."""
        V, N, T, F = w; R, o = B[bone][:3, :3], B[bone][:3, 3]; base = len(V); n = len(rings[0][0])
        for (ring, mid, lift), uvs in zip(rings, tex):
            for p, t in zip(ring, uvs): V.append((bone, 0, *(R.T @ (p - o)))); N.append((bone, 0, *(R.T @ unit(unit(p - mid) + lift)), 0, 0)); T.append(tuple(t))
        for j in range(len(rings) - 1):
            for i in range(n - 1):
                k = base + j * n + i; out = np.add(N[k][2:5], N[k + 1][2:5]) + np.add(N[k + n][2:5], N[k + n + 1][2:5])
                for t in ((k, k + 1, k + n + 1), (k, k + n + 1, k + n)):
                    x, y, z = (np.array(V[c][2:5]) for c in t); c = np.cross(y - x, z - x)
                    if np.linalg.norm(c) > 1e-4: F.append((t if c @ out > 0 else t[::-1],) * 3 + (b'',))
    a, b = ([], [], [], []), ([], [], [], [])
    for k in range(0, len(P), 10):
        rows = [[k, k + 1, k + 4, k], [k + 3, k + 2, k + 5, k + 3], [k + 7, k + 6, k + 8, k + 7], [k + 9] * 4]; G = P[rows]; U = np.array([[uv[i] for i in r] for r in rows], float); bone = q.v[k][0]; rings, tex = [], []
        G[1:3] += (G[1:3] - (G[[0]] * [[[2]], [[1]]] + G[[3]] * [[[1]], [[2]]]) / 3) * .35                   # a little more bent, as the arc runs inside of its knees
        for t in (0, .2, .4, .6, .8, 1): w = np.array([(1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3]); g = np.tensordot(w, G, 1); rings.append((g, g[:3].mean(0) + [0, 0, 1e-3], np.zeros(3))); tex.append(np.tensordot(w, U, 1))
        rings[-1] = (rings[-1][0] + np.array([(p - rings[-2][1]) * 1 for p in rings[-2][0]]) * .35, rings[-1][1], rings[-1][2]); build(a, rings, bone, tex)
    for k in range(0, len(Q), 6):
        top, foot = Q[k], Q[k + 5]; d = unit(top - foot); e = unit(np.cross(d, [1, 0, .2])); g = np.cross(d, e); long = np.linalg.norm(top - foot); wide = np.linalg.norm(Q[k + 1] - Q[k + 3]) / 2; rings, tex = [], []
        for h0, w0, up in ((-.04, .12, -1.2), (.16, .74, -.5), (.50, 1.04, .1), (.82, .74, .6), (1.06, .16, 1.5)):
            c = foot + d * long * h0; rings.append((np.array([c + (e * np.cos(x) + g * np.sin(x)) * wide * w0 for x in np.linspace(0, 2 * np.pi, 6)]), c, d * up)); tex.append([(i / 5, np.clip(1 - h0, .01, .99)) for i in range(6)])
        build(b, rings, h.v[k][0], tex)
    q.v, q.n, q.t, q.f = a; h.v, h.n, h.t, h.f = b; h.file = 'ownnoriabud.jpg'
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); m = make(content); bmd.save(m, os.path.join(folder, 'Object06.bmd'))
    mufiles.write(Image.fromarray(picture(os.path.join(content, PLACE)).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownnoriafern.ozt')); print('Object06', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
    m = leaf(content); bmd.save(m, os.path.join(folder, 'Object08.bmd')); mufiles.write(Image.fromarray(leaf_picture(os.path.join(content, PLACE)).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownnorialeaf.ozt')); print('Object08', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
    m = stalks(content); bmd.save(m, os.path.join(folder, 'Object02.bmd')); mufiles.write(Image.fromarray(bud_picture(os.path.join(content, PLACE)).round().astype(np.uint8), 'RGB'), os.path.join(folder, 'ownnoriabud.ozj')); print('Object02', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
