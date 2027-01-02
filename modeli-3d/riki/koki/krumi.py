"""krumi.py <Content> <out Content>: the small plants of Lorencia: round bushes with blades of grass
(Grass03, Grass04) and the creepers on the ground (Grass01, Grass02).

They stay the game's own plants: the same places, sizes, bones and mean colours.  The flat hats of a
bush become domes covered with small leaves, the stiff cards of grass bend outwards, the creepers
rise a little between their edges.  New pictures, leaf by leaf and blade by blade:
ownbush.ozt, ownblade.ozt, ownvine.ozt.
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles, ozols
from ozols import MAP, blur, find, paint, same_mean, spread
GREY = np.array([.299, .587, .114])
rg = np.random.default_rng(3)


def tones(folder, name, low=3, high=4):
    """Mean colour of the original picture, its shade and its light."""
    o = np.asarray(mufiles.read(find(folder, name)).convert('RGBA'), float); lit = o[o[..., 3] > 100][:, :3]; order = np.argsort(lit @ GREY); n = len(order)
    return o, lit.mean(0), lit[order[:n // low]].mean(0), lit[order[-n // high:]].mean(0)


def large(a, size, soft):
    """A layer of the small original picture, large and smooth."""
    return np.asarray(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).resize((size, size), Image.BICUBIC).filter(ImageFilter.GaussianBlur(soft)), float)


def finish(a, mean, gain=1.):
    a[..., :3] = np.clip(same_mean(a[..., :3], a[..., 3], mean) * gain, 0, 255)
    return spread(a)


def bush_picture(folder, size=512):
    """A bush from above: small leaves in a round clump, its rim ragged as in the original."""
    o, mean, shade, light = tones(folder, 'tree_01.OZT')
    ozols.TINT[:] = [t / (t @ GREY) * (mean @ GREY) / mean for t in (shade, light)]
    yy, xx = np.mgrid[0:size, 0:size] / size - .5 + .5 / size; r, t = np.hypot(xx, yy), np.arctan2(yy, xx); ph = rg.uniform(0, 6.28, 4)
    rim = .385 + .025 * np.sin(5 * t + ph[0]) + .035 * np.sin(11 * t + ph[1]) + .050 * np.sin(19 * t + ph[2]) + .030 * np.sin(31 * t + ph[3])
    level = large(o[..., :3] @ GREY, size, 12) / (mean @ GREY); level = np.clip(1 + (level / level[r < .3].mean() - 1) * 1.7, .35, 1.9)
    a = paint((r < rim).astype(float), mean * level[..., None], 2300, .056 * size)
    return finish(a, mean)


def blade_picture(folder, size=256, over=4):
    """A tuft of grass: single blades, dark below, yellow at the tips."""
    o, mean, shade, light = tones(folder, 'tree_02.OZT', 2, 5)
    W = size * over; im = Image.new('RGBA', (W, W), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    many = 26
    for k in range(many):
        near = k / many; x0 = rg.uniform(.22, .78); lean = (x0 - .5) * rg.uniform(.5, 1.1) + rg.normal(0, .05); high = rg.uniform(.55, .97) * (1 - .35 * abs(x0 - .5)); wide = rg.uniform(.015, .029); bow = rg.normal(0, .05)
        own = rg.uniform(.8, 1.2) * (.55 + .55 * near); n = 70; prev = None; gold = rg.uniform(.2, 1.5)
        for j in range(n + 1):
            t = j / n; x = x0 + lean * t ** 1.6 + bow * np.sin(np.pi * t); y = 1 - high * t; w = wide * (1 - t ** 2.5) ** .8 * (.75 + .5 * min(t * 3, 1)) + .0012
            if prev:
                f = np.clip((t - .25) * 1.5 * gold, 0, 1); c = (shade * (1 - f) + light * f) * own
                for s, g in ((-1, 1.18), (1, .84)):
                    d.polygon([tuple(W * np.array(q)) for q in ((prev[0], prev[1]), (prev[0] + s * prev[2], prev[1]), (x + s * w, y), (x, y))], fill=(*np.clip(c * g, 0, 255).astype(int), 255))
            prev = (x, y, w)
    return finish(np.asarray(im.resize((size, size), Image.LANCZOS), float).copy(), mean)


def vine_picture(folder, size=256, over=4):
    """A creeper: a winding stem from the lower edge to the upper one, with side twigs and leaves."""
    o, mean, shade, light = tones(folder, 'tree_08.OZT')
    W = size * over; im = Image.new('RGBA', (W, W), (0, 0, 0, 0)); d = ImageDraw.Draw(im); leaves = []
    def stem(points, wide):
        for k in range(len(points) - 1):
            d.line([tuple(points[k] * W), tuple(points[k + 1] * W)], fill=(*(mean * rg.uniform(.62, .8)).astype(int), 255), width=max(int(wide * W * (1 - .6 * k / len(points))), 2))
    main = np.array([[.5 + .13 * np.sin(2 * np.pi * v) + .05 * np.sin(4 * np.pi * v), 1 - v] for v in np.linspace(0, 1, 60)]); stem(main, .011)
    for k, v in enumerate(np.arange(.06, .98, .15)):
        side = 1 if k % 2 else -1; p = main[int(v * 59)]; a = -np.pi / 2 + side * rg.uniform(.75, 1.35); l = rg.uniform(.24, .44); bend = rg.normal(0, .5)
        q = [p]
        for j in range(14): q.append(q[-1] + np.array([np.cos(a + bend * j / 14), np.sin(a + bend * j / 14)]) * l / 14)
        q = np.array(q); q[:, 1] = np.clip(q[:, 1], .035, .965); q[:, 0] = np.clip(q[:, 0], .03, .97); stem(q, .007)
        for j in range(3, 15, 3):
            for s in (1, -1):
                if rg.random() < .80: leaves.append((q[j], a + bend * j / 14 + s * rg.uniform(.55, 1.15), rg.uniform(.095, .150) * (1.1 - .25 * j / 14)))
        leaves.append((q[-1], a + bend, .12))
    for v in np.arange(.07, .95, .11): leaves.append((main[int(v * 59)], rg.uniform(0, 2 * np.pi), rg.uniform(.08, .125)))
    rg.shuffle(leaves)
    for k, (p, a, l) in enumerate(leaves):
        e, n = np.array([np.cos(a), np.sin(a)]), np.array([-np.sin(a), np.cos(a)]); f = np.clip(k / len(leaves) * .8 + rg.normal(.1, .22), 0, 1); c = (shade * (1 - f) + light * f) * rg.uniform(.9, 1.1)
        out = [(0, 0), (.15, .16), (.35, .29), (.55, .30), (.78, .19), (1, 0)]
        shape = lambda s, o=(0, 0): [tuple((p + e * l * u + n * s * w * l + o) * W) for u, w in out]
        d.polygon(shape(1, (.006, .010)) + shape(-1, (.006, .010))[::-1], fill=(*np.clip(mean * .30, 0, 255).astype(int), 255))
        for s in (1, -1): d.polygon(shape(s), fill=(*np.clip(c * (1.16 if (n * s)[1] < 0 else .84), 0, 255).astype(int), 255))
        d.line([tuple(p * W), tuple((p + e * l * .92) * W)], fill=(*np.clip(c * 1.25, 0, 255).astype(int), 255), width=max(int(.0035 * W), 1))
    return finish(np.asarray(im.resize((size, size), Image.LANCZOS), float).copy(), mean)


class Plant:
    """Points of a mesh in the world of the model, and a new mesh in place of it."""
    def __init__(self, q, B):
        self.q, self.B = q, B; self.V, self.N, self.T, self.F = [], [], [], []
        at = lambda v: B[v[0]][:3] @ [*v[2:5], 1]
        self.at, self.way, self.uv, near = {}, {}, {}, {}
        for f in q.f:
            for v, n, t in zip(*f[:3]): self.at[v] = at(q.v[v]); self.way[v] = B[q.n[n][0]][:3, :3] @ q.n[n][2:5]; self.uv[v] = np.array(q.t[t], float)
            for v in f[0]: near.setdefault(v, set()).update(f[0])
        seen, self.parts = set(), []
        for v in sorted(near):
            if v in seen: continue
            todo, part = [v], []
            while todo:
                k = todo.pop()
                if k in seen: continue
                seen.add(k); part.append(k); todo += near[k]
            self.parts.append(part)

    def point(self, p, light, uv, bone):
        R, o = self.B[bone][:3, :3], self.B[bone][:3, 3]
        self.V.append((bone, 0, *(R.T @ (p - o)))); self.N.append((bone, 0, *(R.T @ detail.unit(light)), 0, 0)); self.T.append(tuple(uv)); return len(self.V) - 1

    def face(self, *t):
        w = lambda k: self.B[self.V[k][0]][:3] @ [*self.V[k][2:5], 1]; x, y, z = map(w, t)
        light = self.B[self.N[t[0]][0]][:3, :3] @ self.N[t[0]][2:5]
        self.F.append((t if np.cross(y - x, z - x) @ light > 0 else t[::-1],) * 3 + (b'',))

    def grid(self, rows):
        for a, b in zip(rows, rows[1:]):
            for i in range(len(a) - 1): self.face(a[i], a[i + 1], b[i + 1]); self.face(a[i], b[i + 1], b[i])

    def store(self, name):
        q = self.q; q.v, q.n, q.t, q.f, q.file = self.V, self.N, self.T, self.F, name


def domes(x):
    """A hat (a point and six around it) -> a dome of 24 triangles."""
    for part in x.parts:
        top = min(part, key=lambda v: np.abs(x.uv[v] - .5).sum()); rim = [v for v in part if v != top]; bone = x.q.v[top][0]; C = x.at[top]
        turn = {v: np.arctan2(*(x.uv[v] - .5)[::-1]) for v in rim}; rim.sort(key=turn.get); A = np.array([turn[v] for v in rim]); P = np.array([x.at[v] - C for v in rim])
        size = np.hypot(*P[:, :2].T).mean(); flat = np.array([np.interp(a, [A[-1] - 2 * np.pi, *A, A[0] + 2 * np.pi], [P[-1, k], *P[:, k], P[0, k]]) for a in np.linspace(-np.pi, np.pi, 8, endpoint=False) for k in range(3)]).reshape(8, 3)
        angles = np.linspace(-np.pi, np.pi, 8, endpoint=False); mean = flat[:, :2].mean(0)
        centre = x.point(C, x.way[top], (.5, .5), bone); rings = []
        for r in (.52, 1.):
            ring = []
            for k, a in enumerate(angles):
                p = flat[k] * r; p[2] = flat[k][2] * r ** 1.9 + size * .05 * (1 - r) + rg.normal(0, .02) * size       # round on top, steep at the rim
                out = detail.unit(np.array([*flat[k][:2], 0])); l = detail.unit(x.way[rim[int(np.abs(np.angle(np.exp(1j * (A - a)))).argmin())]])
                ring.append(x.point(C + p, l + out * .45 * r, (.5 + .5 * r * np.cos(a), .5 + .5 * r * np.sin(a)), bone))
            rings.append(ring + ring[:1])
        for k in range(8): x.face(centre, rings[0][k], rings[0][k + 1])
        x.grid(rings)


def cards(x, along, across, lift):
    """Every four-cornered card of a part -> a grid of smaller ones, bent by lift(s, t, size, light)."""
    done = {}
    for a, b in zip(x.q.f[::2], x.q.f[1::2]):
        ids = list(dict.fromkeys([*a[0], *b[0]])); uv = {v: x.q.t[t] for f in (a, b) for v, t in zip(f[0], f[2])}
        corner = {(round(float(uv[v][0])), round(float(uv[v][1]))): v for v in ids}
        if len(corner) != 4: raise SystemExit('a card without four corners')
        p = {k: x.at[v] for k, v in corner.items()}; l = {k: x.way[v] for k, v in corner.items()}; bone = x.q.v[ids[0]][0]; size = np.linalg.norm(p[0, 0] - p[1, 1]); rows = []
        mix = lambda q, s, t: (q[0, 0] * (1 - s) + q[1, 0] * s) * (1 - t) + (q[0, 1] * (1 - s) + q[1, 1] * s) * t
        for j in range(along + 1):
            row = []
            for i in range(across + 1):
                s, t = i / across, j / along; light = detail.unit(mix(l, s, t))
                row.append(x.point(mix(p, s, t) + lift(s, t, size, light), light, (.004 + .992 * s, .004 + .992 * t), bone))
            rows.append(row)
        x.grid(rows)


def make(content, name):
    m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = detail.pose(m)
    for q in m.meshes:
        x = Plant(q, B); file = q.file.lower()
        if file.startswith('tree_01'): domes(x); x.store('ownbush.tga')
        elif file.startswith('tree_02'):
            # v = 1 is the foot: the blades lean out with their height
            cards(x, 3, 1, lambda s, t, size, l: np.array([l[0], l[1], 0]) * size * .10 * ((1 - t) ** 2 - .5 * (1 - t))); x.store('ownblade.tga')
        else:
            high = rg.uniform(.7, 1.3, 400); cards(x, 2, 2, lambda s, t, size, l: np.array([0, 0, size * .075 * 4 * s * (1 - s) * (.5 + 2 * t * (1 - t))])); x.store('ownvine.tga')
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; source = os.path.join(content, MAP); folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name, picture in (('ownbush', bush_picture), ('ownblade', blade_picture), ('ownvine', vine_picture)):
        mufiles.write(Image.fromarray(picture(source).round().astype(np.uint8), 'RGBA'), os.path.join(folder, name + '.ozt'))
    for name in ('Grass01', 'Grass02', 'Grass03', 'Grass04'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
