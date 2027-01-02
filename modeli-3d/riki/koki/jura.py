"""jura.py <Content> <out Content>: the plants of Atlans: kelp (Object25, Object26), sea grass (Object32, Object34), the yellow coral (Object06) and the
red coral (Object07), the round leaves (Object27) and the
gardens made of all of them (Object28, Object29).

The corals were a few bent sheets with a coral painted on them.  Now every branch of the same painting is traced and built as a round branch at the
place where the sheet had it, and the branches leave the sheet a little to both sides.  The polyps of the red coral are small round lumps in their
painted colours.  The kelp was a flat band; now a leaf has a midrib, lifted halves and wavy edges, and still sways on its own bones.
The sea grass was a card with lines; now every line is a bent blade that narrows to a tip.
New pictures: ownatlansgrass.ozt (one blade), ownatlanskelp.ozt (the same leaf, sharp, with veins) and ownatlanscoral.ozj (the skin of both corals in the old colours).
"""
import copy, os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find, spread
from apali import pieces
from celms import Skin
from karogs import blur
from paparde import curve
from muskuli import relief, swell
PLACE = os.path.join('map', '07-Atlans', 'objects')
unit = detail.unit
rg = np.random.default_rng(7)
N = 128


# ---- the painting: a mask, its middle lines, and how thick the branch is there
def thin(a):
    """Zhang and Suen: the middle lines of a mask."""
    a = np.pad(a.astype(np.uint8), 1)
    while True:
        gone = 0
        for step in (0, 1):
            p = [np.roll(a, s, (0, 1)) for s in ((1, 0), (1, -1), (0, -1), (-1, -1), (-1, 0), (-1, 1), (0, 1), (1, 1))]; near = sum(x.astype(int) for x in p); turns = sum(((p[i] == 0) & (p[(i + 1) % 8] == 1)).astype(int) for i in range(8))
            x, y = (p[0] * p[2] * p[4], p[2] * p[4] * p[6]) if step == 0 else (p[0] * p[2] * p[6], p[0] * p[4] * p[6]); k = (a == 1) & (near >= 2) & (near <= 6) & (turns == 1) & (x == 0) & (y == 0); gone += k.sum(); a[k] = 0
        if not gone: return a[1:-1, 1:-1].astype(bool)


def inside(mask):
    """How far each point of the mask is from the outside, in pixels."""
    d, a = np.zeros(mask.shape), mask.copy(); k = 0
    while a.any():
        d += a * (1 if k % 2 else 1); b = np.pad(a, 1); near = b[:-2, 1:-1] & b[2:, 1:-1] & b[1:-1, :-2] & b[1:-1, 2:]; a = a & (near if k % 2 == 0 else near & b[:-2, :-2] & b[2:, 2:] & b[:-2, 2:] & b[2:, :-2]); k += 1
    return d


def branches(mask, least):
    """-> the lines between the forks and the ends, as lists of (row, column); short ends are left out."""
    L = thin(mask); dots = {tuple(p) for p in np.argwhere(L)}; ways = lambda p: [(p[0] + i, p[1] + j) for i, j in ((0, 1), (1, 0), (0, -1), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)) if (p[0] + i, p[1] + j) in dots]
    knots = {p for p in dots if len(ways(p)) != 2}; done, out = set(), []
    for p in sorted(knots):
        for q in ways(p):
            if (p, q) in done: continue
            line = [p, q]; done.add((p, q))
            while line[-1] not in knots:
                go = [x for x in ways(line[-1]) if x != line[-2] and x not in line[-3:]]
                if not go: break
                line.append(go[0])
            done.add((line[-1], line[-2])); free = len(ways(line[0])) == 1 or len(ways(line[-1])) == 1
            if len(line) >= (least if free or least > 9 else 3): out.append(line if len(ways(line[-1])) == 1 or len(ways(line[0])) != 1 else line[::-1])
    return out


# ---- from the painting onto the bent sheet
class Sheet:
    def __init__(self, q, P, faces):
        self.t = [(np.array([P[i] for i in f[0]]), np.array([q.t[i][:2] for i in f[2]], float)) for f in faces]; self.n = [unit(np.cross(p[1] - p[0], p[2] - p[0])) for p, _ in self.t]; s = self.n[0]; self.n = [n if n @ s > 0 else -n for n in self.n]; mid = np.array([p.mean(0) for p, _ in self.t]); self.mid, self.N = mid, np.array(self.n)
        self.size = np.sqrt(np.median([np.linalg.norm(np.cross(p[1] - p[0], p[2] - p[0])) / max(abs(np.linalg.det(np.array([t[1] - t[0], t[2] - t[0]]))), 1e-4) for p, t in self.t])) / N

    def at(self, u, v):
        best = None
        for (p, t), n in zip(self.t, self.n):
            M = np.array([t[1] - t[0], t[2] - t[0]]).T
            if abs(np.linalg.det(M)) < 1e-4: continue
            a, b = np.linalg.solve(M, [u - t[0][0], v - t[0][1]]); out = max(0, -a, -b, a + b - 1)
            if best is None or out < best[0]: best = (out, p[0] + a * (p[1] - p[0]) + b * (p[2] - p[0]))
        w = np.exp(-(np.linalg.norm(self.mid - best[1], axis=1) / 30) ** 2) + 1e-6; return best[1], unit((self.N * w[:, None]).sum(0))


def branch(s, line, thick, sheet, lift, sides, uv, tall):
    """A round branch along the traced line; lift(row, column): how far it leaves the sheet there."""
    line = np.array(line, float); n = max(2, int(round(len(line) / 9)) + 1); k = np.linspace(0, len(line) - 1, n); soft = np.array([line[max(0, int(x) - 2):int(x) + 3].mean(0) for x in k]); soft[0], soft[-1] = line[0], line[-1]; mid, way = [], []
    for r, c in soft: p, w = sheet.at((c + .5) / N, (r + .5) / N); mid.append(p + w * lift(r, c)); way.append(w)
    mid = np.array(mid); rad = np.array([thick[tuple(line[int(round(x))].astype(int))] for x in k]) * sheet.size * .52; rad = np.maximum(np.convolve(np.r_[rad[0], rad, rad[-1]], (.25, .5, .25), 'valid'), .62 * sheet.size); along = np.gradient(mid, axis=0); a = np.arange(sides + 1) / sides * 2 * np.pi; rows, tex, cen = [], [], []
    mid[0] -= unit(along[0]) * rad[0] * .6; M = np.r_[mid, [mid[-1] + unit(along[-1]) * rad[-1] * .8]]; A = np.r_[along, along[-1:]]; Q = np.r_[rad * np.where(np.arange(n) % 2, 1.08, .95), rad[-1] * .3]; v = rg.random()
    for i, (p, d, r) in enumerate(zip(M, A, Q)): d = unit(d); w = way[min(i, n - 1)]; x = unit(w - d * (w @ d) + 1e-6); y = np.cross(d, x); rows.append(p + r * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y)); tex.append(np.c_[uv[0] + (uv[1] - uv[0]) * (.5 - .5 * np.cos(a / 2)), np.full(sides + 1, .03 + .52 * abs(((v + i * tall) % 2) - 1))]); cen.append(p)
    first = len(s.q.n); s.grid(rows, tex, lambda i, j, p: p - cen[i] + (unit(along[-1]) * .5 * Q[i] if i == n else 0))
    s.q.n[first:] = [(b, 0, *unit(unit(np.array(x[:3])) + s.R.T @ [0, 0, .55]), *x[3:]) for b, _, *x in s.q.n[first:]]        # light falls through the water from above


BALL = np.array([(1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)], float)


def lump(s, p, r, uv):
    """A polyp: eight faces with round shading."""
    a = rg.random() * 6.28; M = np.linalg.qr(rg.normal(0, 1, (3, 3)))[0]; k = [s.point(p + M @ b * r * rg.uniform(.8, 1.2), M @ b, (uv[0] + .03 * b[0], uv[1] + .03 * b[1])) for b in BALL]
    for x in (0, 1):
        for y in (2, 3):
            for z in (4, 5): s.face(k[x], k[y], k[z])


def painting(folder, name): return np.asarray(mufiles.read(find(folder, name)).convert('RGBA').resize((N, N), Image.BICUBIC), float)


def coral(content, m, q, B):
    folder = os.path.join(content, PLACE); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); sheets = [Sheet(q, P, f) for f in pieces(q, P)]; old = copy.deepcopy(q); s = Skin(q, B[q.v[0][0]], q.v[0][0]); red = q.file.lower().startswith('bu02'); least = 9 if len(sheets) < 4 else 14; o = painting(folder, 'bu02.OZT' if red else 'bu01.OZT'); L, C = o[..., :3].mean(-1), o[..., 0] - o[..., 1]
    solid = o[..., 3] > 110
    if red:                                                # the white stem and boughs; everything else is polyps
        g = np.exp(-(np.arange(-4, 5) / 1.4) ** 2 / 2); white = blur(np.pad(((C < 62) & solid).astype(float), 4), g / g.sum())[4:-4, 4:-4] > .42; lines, thick = branches(white, least), inside(white); cells = [(r, c) for r in range(3, N, 6) for c in range(3, N, 6) if ((C > 50) & solid)[max(0, r - 3):r + 3, max(0, c - 3):c + 3].mean() > .42]
    else: lines, thick, cells = branches(solid, least), inside(solid), []
    for sheet in sheets:
        p1, p2 = rg.random(2) * 6.28; lift = lambda r, c: np.hypot(r - N, c - N) / N * 13 * np.sin(c * .085 + p1) * np.cos(r * .075 + p2)
        for l in lines: branch(s, l, thick, sheet, lift, 5 if thick[tuple(l[len(l) // 2])] > 3 else 3, (.52, .98) if red else (.02, .48), .11)
        for r, c in cells: p, w = sheet.at((c + rg.uniform(-2, 2)) / N, (r + rg.uniform(-2, 2)) / N); lump(s, p + w * (lift(r, c) + rg.normal(0, 3)), sheet.size * rg.uniform(1.5, 2.9), (.25 + .17 * rg.uniform(-1, 1), .80 + .1 * rg.uniform(-1, 1)))
    q.file = 'ownatlanscoral.jpg'
    old.tex = len(m.meshes); m.meshes.append(old)          # the finest twigs stay painted


def skin(content):
    """Left half: the yellow coral, its lower part the red polyps; right half: the white stem of the red coral."""
    folder = os.path.join(content, PLACE); S = 256; a = np.zeros((S, S, 3)); noise = lambda n: np.asarray(Image.fromarray((rg.random((n, n)) * 255).astype(np.uint8)).resize((S, S), Image.BICUBIC), float) / 255; fine, mid = noise(90), noise(28); y = painting(folder, 'bu01.OZT'); y = y[y[..., 3] > 200][:, :3]; r = painting(folder, 'bu02.OZT'); r = r[r[..., 3] > 200][:, :3]; c = r[:, 0] - r[:, 1]
    def skin_of(px, k, more=1.18): o = px[np.argsort(px.mean(1))]; n = len(o); lo, hi = o[:n // 5].mean(0), o[-n // 5:].mean(0); t = np.clip(k, 0, 1)[..., None]; x = lo + (hi - lo) * t; return x * (px.mean() / x.mean()) * more
    k = .45 + .5 * (mid - .5) + .55 * (fine - .5); white = skin_of(r[c < 45], k); pink = skin_of(r[c > 70], k); gold = skin_of(y, k, .92) * (1.04, .97, .80); h = S // 2; a[:, :h], a[:, h:] = gold[:, :h], white[:, h:]; a[int(S * .62):, :h] = pink[int(S * .62):, :h]; return np.clip(a, 0, 255), gold


def kelp_picture(content):
    o = np.asarray(mufiles.read(find(os.path.join(content, PLACE), 'bu03.OZT')).convert('RGBA'), float); W, H = 128, 512; c = o[..., 3] > 90; row = np.array([o[i][c[i]][:, :3].mean(0) if c[i].any() else [0, 0, 0] for i in range(len(o))]); row[~c.any(1)] = row[c.any(1)].mean(0); base = np.array([np.interp((np.arange(H) + .5) / H * len(o), np.arange(len(o)), np.convolve(np.pad(row[:, i], 3, mode='edge'), np.ones(7) / 7, 'valid')) for i in range(3)]).T
    al = np.asarray(Image.fromarray(o[..., 3].astype(np.uint8)).resize((W, H), Image.BICUBIC), float) > 70; half = np.array([np.ptp(np.flatnonzero(x)) / 2 if x.any() else 0 for x in al]); mid = np.array([np.flatnonzero(x).mean() if x.any() else W / 2 for x in al]); g = np.exp(-(np.arange(-40, 41) / 14) ** 2 / 2); g /= g.sum(); half, mid = (np.convolve(np.pad(x, 40, mode='edge'), g, 'valid') for x in (half, mid)); up = (np.arange(H) + .5) / H
    half *= np.clip(up / .05, 0, 1) ** .55; X = (np.arange(W) + .5)[None] - mid[:, None]; x = X / np.maximum(half[:, None], 1); ax = abs(x); t = up[:, None]; noise = np.asarray(Image.fromarray((rg.random((60, 14)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), float) / 255; f = (t * 11 + .55 * ax + .15 * np.sign(x)) % 1 - .5; vein = np.exp(-(f / (.075 * (1.15 - ax))) ** 2); rib = np.exp(-(X / (2. + 2.4 * t)) ** 2); edge = 1 - .035 * (1 + np.sin(t * 46 + 1.5 * np.sign(x))) - .018 * (1 + np.sin(t * 150 + 2 * x))
    k = .88 + .16 * noise + .22 * vein * (1 - ax) + .30 * rib - .22 * np.exp(-((X - 4.5) / 3) ** 2) - .20 * ax ** 3 + .10 * np.cos(f * 6.28); a = base[:, None] * k[..., None]; a = a * (o[c][:, :3].mean() / a[ax < .9].mean()) * .86; return np.concatenate([np.clip(a, 0, 255), np.where(ax < edge, 255., 0)[..., None]], -1)


def kelp(q, B, file='ownatlanskelp.tga', lift=.17, wave=.10):
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); uv = {i: q.t[t][:2] for f in q.f for i, t in zip(f[0], f[2])}; leaves = pieces(q, P); V, NN, T, F = [], [], [], []
    for faces in leaves:
        ids = sorted({i for f in faces for i in f[0]}); rows = sorted({round(float(uv[i][1]), 2) for i in ids}, reverse=True); g = [sorted((i for i in ids if round(float(uv[i][1]), 2) == r), key=lambda i: uv[i][0]) for r in rows]; A, E = np.array([P[r[0]] for r in g]), np.array([P[r[-1]] for r in g]); n = 2 * (len(g) - 1); phase, curl = rg.random(2) * 6.28; size = np.linalg.norm(A - E, axis=1).mean(); pts, bones, tex = [], [], []
        for j in range(n + 1):
            t = (len(g) - 1) * j / n; a, e = curve(A, t), curve(E, t); d = curve(A + E, min(t + .2, len(g) - 1)) - curve(A + E, max(t - .2, 0)); w = unit(np.cross(e - a, d)); f = j / n
            for i, x in enumerate((-1, -.5, 0, .5, 1)): pts.append((a + e) / 2 + (e - a) / 2 * x * (1 - .05 * x * x) + w * size * (lift * abs(x) ** 1.3 + wave * x * x * np.sin(j * 1.9 + phase + 1.2 * np.sign(x)) - lift * .3)); tex.append((.5 + .5 * x, rows[0] + (rows[-1] - rows[0]) * f))
            bones.append(q.v[g[int(round(t + 1e-6))][0]][0])
        pts = np.array(pts).reshape(n + 1, 5, 3); nor = np.zeros_like(pts)
        for j in range(n + 1):
            for i in range(5): nor[j, i] = unit(np.cross(pts[j, min(i + 1, 4)] - pts[j, max(i - 1, 0)], pts[min(j + 1, n), i] - pts[max(j - 1, 0), i]))
        want = np.sign(sum(np.cross(P[f[0][1]] - P[f[0][0]], P[f[0][2]] - P[f[0][0]]) @ nor[n // 2, 2] for f in faces[:1])) or 1.
        both = len(faces) > 2 * (len(g) - 1) - 1 and False; base = len(V)
        for j in range(n + 1):
            R, o = B[bones[j]][:3, :3], B[bones[j]][:3, 3]
            for i in range(5): up = unit(nor[j, i] * want * .55 + np.array([0, 0, .75])); V.append((bones[j], 0, *(R.T @ (pts[j, i] - o)))); NN.append((bones[j], 0, *(R.T @ up), 0, 0)); T.append(tuple(float(x) for x in tex[j * 5 + i]))
        for j in range(n):
            for i in range(4): k = base + j * 5 + i; F += [(t,) * 3 + (b'',) for t in ((k, k + 1, k + 6), (k, k + 6, k + 5))]
    q.v, q.n, q.t, q.f, q.file = V, NN, T, F, file


def grass_picture(content):
    o = np.asarray(mufiles.read(find(os.path.join(content, PLACE), 'bu04.OZT')).convert('RGBA'), float); px = o[o[..., 3] > 90][:, :3]; px = px[np.argsort(px.mean(1))]; n = len(px); lo, hi = px[:n // 5].mean(0), px[-n // 5:].mean(0); W, H = 32, 128; x = abs((np.arange(W) + .5) / W * 2 - 1)[None]; t = ((np.arange(H) + .5) / H)[:, None]
    line = np.asarray(Image.fromarray((rg.random((6, 9)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), float) / 255; k = .30 + .55 * (1 - t) + .35 * (line - .5) + .25 * np.exp(-(x / .16) ** 2) - .25 * x ** 3; a = lo + (hi - lo) * np.clip(k, -.3, 1.4)[..., None]; a = a * (px.mean() / a.mean()); return np.concatenate([np.clip(a, 0, 255), np.full((H, W, 1), 255.)], -1)


def grass(q, B):
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); uv = {i: q.t[t][:2] for f in q.f for i, t in zip(f[0], f[2])}; V, NN, T, F = [], [], [], []
    for faces in pieces(q, P):
        ids = sorted({i for f in faces for i in f[0]}); low = sorted((i for i in ids if uv[i][1] > .5), key=lambda i: uv[i][0]); top = sorted((i for i in ids if uv[i][1] <= .5), key=lambda i: uv[i][0]); a, b, c, d = P[low[0]], P[low[-1]], P[top[0]], P[top[-1]]; along = unit(b - a); out = unit(np.cross(b - a, c - a))
        for x in (np.arange(13) + rg.uniform(.1, .9, 13)) / 13:
            foot, tip = a + (b - a) * x, c + (d - c) * np.clip(x + rg.normal(0, .12), -.1, 1.1); foot = foot + out * rg.normal(0, 2.5); tip = foot + (tip - foot) * rg.uniform(.62, 1.12) + out * rg.normal(0, 7); bow = out * rg.normal(0, 5) + along * rg.normal(0, 3); turn = rg.normal(0, .7); side = along * np.cos(turn) + out * np.sin(turn); w = rg.uniform(1.5, 2.5); base = len(V); face = unit(np.cross(side, tip - foot)); up = unit(face * np.sign(face[2] + 1e-6) * .5 + [0, 0, .8])
            for j, (t, r) in enumerate(((0, .8), (.3, 1.), (.62, .8), (.86, .45), (1., .06))):
                p = foot + (tip - foot) * t + bow * np.sin(t * 2.6) ; bone = q.v[(low if t < .5 else top)[0]][0]; R, o = B[bone][:3, :3], B[bone][:3, 3]
                for e in (-1, 1): V.append((bone, 0, *(R.T @ (p + side * e * w * r - o)))); NN.append((bone, 0, *(R.T @ up), 0, 0)); T.append((.5 + .47 * e * max(r, .2), .99 - .98 * t))
            for j in range(4): k = base + j * 2; F += [(t,) * 3 + (b'',) for t in ((k, k + 1, k + 3), (k, k + 3, k + 2))]
    q.v, q.n, q.t, q.f, q.file = V, NN, T, F, 'ownatlansgrass.tga'


def plates(content, q, B):
    """The round leaves that lie on each other: ribs from the middle, and a wavy rim."""
    swell(q, B, relief(mufiles.read(find(os.path.join(content, PLACE), 'bu0.OZT')).convert('RGB'), 2.4, 20., 22.), {None: 7.}, 15., 2); q.n = [(b, 0, *(B[b][:3, :3].T @ unit((lambda n: n * np.sign(n[2] + 1e-6) * .7 + [0, 0, .5])(B[b][:3, :3] @ x[:3]))), 0, 0) for b, _, *x in q.n]


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = np.array(detail.pose(m))
    for q in list(m.meshes):
        kind = q.file.lower().split('.')[0]
        if kind in ('bu01', 'bu02'): coral(content, m, q, B)
        elif kind == 'bu03': kelp(q, B)
        elif kind == 'bu04': grass(q, B)
        elif kind == 'bu0': plates(content, q, B)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    mufiles.write(Image.fromarray(grass_picture(content).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownatlansgrass.ozt')); mufiles.write(Image.fromarray(spread(kelp_picture(content)).round().astype(np.uint8), 'RGBA'), os.path.join(folder, 'ownatlanskelp.ozt')); mufiles.write(Image.fromarray(skin(content)[0].round().astype(np.uint8), 'RGB'), os.path.join(folder, 'ownatlanscoral.ozj'))
    for name in sys.argv[3:] or ('Object25', 'Object26', 'Object32', 'Object34', 'Object06', 'Object07', 'Object27', 'Object28', 'Object29'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
