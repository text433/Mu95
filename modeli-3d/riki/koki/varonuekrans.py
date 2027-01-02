"""varonuekrans.py <Content> <out Content>: the clearing behind the heroes on the character screen (ui/login/Logo05 and its wide form Wide/Logo05).

It stays the same clearing: every tree, fern, stone and ray of light is at its old place with its old colours.  The trunks were tubes with four corners and a
blurred picture; now they are round and uneven, with furrows in the bark and roots that run into the ground.  The ferns have bent fronds with every leaflet,
the stones have a broken surface, and grass stands on the ground that was only painted.
New pictures: ownloginbark.ozj, ownloginfern.ozt, ownlogingrass.ozt.
"""
import copy, os, sys
import numpy as np
from PIL import Image, ImageFilter
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, krumi, mufiles, tarkana
from apali import pieces
from muskuli import relief, swell
from ozols import find, same_mean
PLACE = os.path.join('ui', 'login')
unit = detail.unit
NEAR = 620                      # further to the side only the wide picture sees it: fewer triangles


class Cloth:
    """Collects points, normals and faces of one mesh, in the space of the model."""
    def __init__(self, B, bone): self.R, self.o, self.bone = B[bone][:3, :3], B[bone][:3, 3], bone; self.v, self.n, self.t, self.f = [], [], [], []

    def grid(self, P, N, T, turn=False):
        a, b = P.shape[:2]; k = len(self.v)
        for p, n, t in zip(P.reshape(-1, 3), N.reshape(-1, 3), T.reshape(-1, 2)): self.v.append((self.bone, 0, *(self.R.T @ (p - self.o)))); self.n.append((self.bone, 0, *(self.R.T @ unit(n)), 0, 0)); self.t.append((float(t[0]), float(t[1])))
        for i in range(a - 1):
            for j in range(b - 1):
                q = k + i * b + j
                for f in ((q, q + 1, q + b + 1), (q, q + b + 1, q + b)): self.f.append((f[::-1] if turn else f,) * 3 + (b'',))

    def into(self, q, file): q.v, q.n, q.t, q.f, q.file = self.v, self.n, self.t, self.f, file


def height(content):
    """-1..1: the furrows of the bark over the picture (512 high, 256 wide), closed to the sides."""
    rg = np.random.default_rng(3); W, H = 256, 512; y, x = np.mgrid[:H, :W]; n = lambda a, b: np.asarray(Image.fromarray((np.tile(rg.random((a, b)), (1, 3)) * 255).astype(np.uint8)).resize((W * 3, H), Image.BICUBIC), float)[:, W:2 * W] / 255 - .5
    w = x / W * 11 + 1.5 * n(7, 5) + .9 * n(17, 9); ridge = abs(((w % 1) - .5) * 2); ridge = 1 - ridge ** 2.2; cut = np.clip((n(26, 11) + n(50, 22) * .6 + .12) * 5, 0, 1); return np.clip(ridge * (.45 + .55 * cut) * 1.7 - .75 + n(120, 60) * .4, -1, 1)


def bark(content, H):
    """The colours of the old picture with the furrows in them, lit from the left above as the rays are."""
    o = np.asarray(mufiles.read(find(os.path.join(content, PLACE), 'Main_wood1.ozj')).convert('RGB').resize((256, 512), Image.BICUBIC).filter(ImageFilter.GaussianBlur(5)), float); gy, gx = np.gradient(H); k = np.clip(.80 + .42 * H + 2.2 * gx + 1.5 * gy, .28, 1.75); a = o * k[..., None]; return np.clip(a * (o.mean() / a.mean()), 0, 255)


def trunk(c, q, P, faces, H, rough):
    """A round trunk round the old one: its middle, width and lean from the old rings, its picture at the same side."""
    ids = sorted({i for f in faces for i in f[0]}); uv = {i: q.t[t][:2] for f in faces for i, t in zip(f[0], f[2])}; X = P[ids]; U = np.array([uv[i] for i in ids]); rg = np.random.default_rng(int(abs(X[:, 0].mean() % 1000)) + 7)
    near = abs(X[:, 0].mean()) < NEAR; z = np.sort(np.unique(np.round(X[:, 2] / 6))) * 6; level = [l for l in z]; rings = []
    for l in level:
        s = abs(X[:, 2] - l) < 7
        if s.sum() >= 3: p = X[s]; m = (p[:, :2].min(0) + p[:, :2].max(0)) / 2; rings.append((p[:, 2].mean(), *m, np.linalg.norm(p[:, :2] - m, axis=1).mean(), np.ptp(U[s][:, 1]) < 9 and U[s][:, 1].mean()))
    rings = np.array(sorted(rings)); low, top = X[:, 2].min(), X[:, 2].max()
    if len(rings) < 2: return False
    s = abs(X[:, 2] - rings[0][0]) < 7; m = rings[0][1:3]; A = np.arctan2(X[s][:, 1] - m[1], X[s][:, 0] - m[0]); D = np.exp(2j * np.pi * U[s][:, 0]); way = max((1, -1), key=lambda w: abs((D * np.exp(-1j * w * A)).sum())); first = np.angle((D * np.exp(-1j * way * A)).sum()) / 2 / np.pi      # which side of the picture looks where
    sides, parts = (24, 36) if near and rough == 1 else (12, 14) if near else (9, 7); a = np.arange(sides + 1) / sides * 2 * np.pi; h = low + (top - low) * np.linspace(0, 1, parts + 1) ** (1.5 if near else 1.2); roots = np.sort(rg.uniform(0, 2 * np.pi, 5)); long = rg.uniform(.5, 1.15, 5); G = np.zeros((parts + 1, sides + 1, 3)); T = np.zeros((parts + 1, sides + 1, 2)); wave = rg.uniform(0, 6.28, 4)
    for i, l in enumerate(h):
        mx, my, r, v = (np.interp(l, rings[:, 0], rings[:, k]) for k in (1, 2, 3, 4)); up = l - low; f = np.exp(-up / (r * .75)); g = sum(long[k] * np.exp(-((np.angle(np.exp(1j * (a - roots[k]))) / .30) ** 2)) for k in range(5)); u = (first + way * a / 2 / np.pi) % 1; px = H[np.clip((v % 1) * 511, 0, 511).astype(int) if False else np.full(len(a), int(np.clip((v - np.floor(v)) * 511, 0, 511))), (u * 255.99).astype(int)]
        R = r * (1 + .05 * np.sin(3 * a + wave[0] + up / 70) + .035 * np.sin(5 * a + wave[1] - up / 45) + f * (.25 + .85 * g)) + rough * px * (1 if near else 0) * r * .085; G[i] = np.c_[mx + np.cos(a) * R, my + np.sin(a) * R, np.full(len(a), l - 2 * (i == 0))]; T[i] = np.c_[first + way * a / 2 / np.pi, np.full(len(a), v)]
    N = np.cross(np.gradient(G, axis=1), np.gradient(G, axis=0)); N[:, 0] = N[:, -1] = N[:, 0] + N[:, -1]; mid = G.mean(1, keepdims=True); turn = (N * (G - mid)).sum() < 0; N = -N if turn else N; c.grid(G, N, T, not turn if False else turn); return True


def ferns(c, q, P):
    for number, faces in enumerate(pieces(q, P)):
        ids = sorted({i for f in faces for i in f[0]}); uv = {i: q.t[t][:2] for f in faces for i, t in zip(f[0], f[2])}; rows = [[i for i in ids if a < uv[i][1] <= b] for a, b in ((.75, 2), (.25, .75), (-1, .25))]; X = P[ids]; rg = np.random.default_rng(number)
        if min(map(len, rows)) < 2: continue
        ends = [(P[min(r, key=lambda i: uv[i][0])], P[max(r, key=lambda i: uv[i][0])]) for r in rows]; mid = np.array([(a + b) / 2 for a, b in ends]); half = np.array([(b - a) / 2 for a, b in ends]); near = abs(X[:, 0].mean()) < NEAR; n, cols = (7, 3) if near else (4, 3)
        for young in (0, 1) if near else (0,):
            w = rg.uniform(.7, 1.3) * (1 if number % 2 else -1); M = np.array([[np.cos(w), -np.sin(w), 0], [np.sin(w), np.cos(w), 0], [0, 0, 1]]) if young else np.eye(3); k = rg.uniform(.55, .85) if young else 1.; foot = mid[0]; C = foot + (mid - foot) @ M.T * k; h = half @ M.T * k; t = np.linspace(0, 1, n); L = lambda A: ((1 - t) ** 2)[:, None] * A[0] + (2 * t * (1 - t))[:, None] * (2 * A[1] - (A[0] + A[2]) / 2) + (t ** 2)[:, None] * A[2]
            line, side = L(C), L(h); d = np.gradient(line, axis=0); G = np.zeros((n, cols, 3)); N = np.zeros_like(G); T = np.zeros((n, cols, 2)); x = np.linspace(-1, 1, cols); long = np.linalg.norm(mid[-1] - mid[0])
            for i in range(n):
                up = unit(np.cross(side[i], d[i])); up = up if up[2] >= 0 else -up
                for j, s in enumerate(x): G[i, j] = line[i] + side[i] * s * (1 - .06 * s * s) - up * np.linalg.norm(side[i]) * .30 * abs(s) ** 1.5 + (0, 0, 2); N[i, j] = up * .6 + unit(side[i]) * s * .35 + np.array([0, 0, .6]); T[i, j] = .5 + .5 * s, .995 - .99 * t[i]
            c.grid(G, N, T)


def ground(q, P):
    """The height of the ground at a place."""
    F = np.array([[P[i] for i in f[0][:3]] for f in q.f]); A, B, C = F[:, 0], F[:, 1], F[:, 2]; den = (B[:, 0] - A[:, 0]) * (C[:, 1] - A[:, 1]) - (C[:, 0] - A[:, 0]) * (B[:, 1] - A[:, 1]); ok = abs(den) > 1e-3
    def at(x, y):
        with np.errstate(all='ignore'): u = ((x - A[:, 0]) * (C[:, 1] - A[:, 1]) - (C[:, 0] - A[:, 0]) * (y - A[:, 1])) / den; v = ((B[:, 0] - A[:, 0]) * (y - A[:, 1]) - (x - A[:, 0]) * (B[:, 1] - A[:, 1])) / den
        k = np.flatnonzero(ok & (u >= -1e-3) & (v >= -1e-3) & (u + v <= 1.001)); return None if not len(k) else max(A[i, 2] + u[i] * (B[i, 2] - A[i, 2]) + v[i] * (C[i, 2] - A[i, 2]) for i in k)
    return at


def grass(c, at, count, box):
    """Tufts of three cards that cross, in patches, more of them in front."""
    rg = np.random.default_rng(21); spots = np.c_[rg.uniform(box[0], box[2], 70), rg.uniform(box[1], box[3], 70)]; made = 0
    while made < count:
        x, y = spots[rg.integers(70)] + rg.normal(0, 42, 2) if rg.random() < .75 else (rg.uniform(box[0], box[2]), rg.uniform(box[1], box[3])); z = at(x, y)
        made += 1
        if z is None: continue
        high, wide = rg.uniform(9, 20), rg.uniform(13, 21); w0 = rg.uniform(0, np.pi)
        for k in range(2):
            w = w0 + k * np.pi / 2 + rg.normal(0, .2); d = np.array([np.cos(w), np.sin(w), 0]) * wide / 2; lean = np.array([rg.normal(0, 3.), rg.normal(0, 3.), 0]); p = np.array([x, y, z - 1.5]); G = np.array([[p - d, p + d], [p - d + lean + (0, 0, high), p + d + lean + (0, 0, high)]]); flip = rg.random() < .5; u = (1, 0) if flip else (0, 1); c.grid(G, np.tile([0, 0, 1.], (2, 2, 1)) + rg.normal(0, .12, 3), np.array([[(u[0], .99), (u[1], .99)], [(u[0], .02), (u[1], .02)]]))


def make(content, name, H):
    path = os.path.join(content, PLACE, name); m = bmd.load(path); B = [np.array(b) for b in detail.pose(m)]; file = {q.file.lower().rsplit('.', 1)[0]: q for q in m.meshes}; where = lambda q: np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v])
    earth = next(q for q in m.meshes if q.file.lower().endswith('earth.jpg')); at = ground(earth, where(earth))
    for key in ('main_wood1', 'main_wood2'):
        q = file[key]; P = where(q); c = Cloth(B, q.v[0][0]); [trunk(c, q, P, f, H, 1. if key == 'main_wood1' else .7) for f in pieces(q, P)]; c.into(q, 'ownloginbark.jpg')
    q = file['main_wood3']; c = Cloth(B, q.v[0][0]); ferns(c, q, where(q)); c.into(q, 'ownloginfern.tga')
    q = file['main_stone']; h = relief(mufiles.read(find(os.path.join(content, PLACE), 'Main_stone.ozj')).convert('RGB'), 3., 22., 26.); swell(q, B, h, {None: 2.6}, 7.5, 3)
    q = copy.deepcopy(file['main_wood4']); c = Cloth(B, q.v[0][0]); grass(c, at, 1100, (-420, -400, 560, 330)); c.into(q, 'ownlogingrass.tga'); q.tex = len(m.meshes); m.meshes.append(q)
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(os.path.join(folder, 'Wide'), exist_ok=True); H = height(content); put = lambda a, mode, name: mufiles.write(Image.fromarray(np.asarray(a).round().clip(0, 255).astype(np.uint8), mode), os.path.join(folder, name))
    tarkana.PLACE = PLACE; put(bark(content, H), 'RGB', 'ownloginbark.ozj'); put(np.asarray(tarkana.fern_picture(content, 'Main_wood3.ozt'), float) * (.94, .80, .62, 1), 'RGBA', 'ownloginfern.ozt')          # the old ones let the olive of the ground through
    def tones(f, n, low=3, high=4, o=krumi.tones):          # the green of the old tufts and the olive of the ground that it stands on
        a, *x = o(os.path.join(content, PLACE), 'Main_wood4.ozt', low, high); e = np.asarray(mufiles.read(find(os.path.join(content, PLACE), 'WideEarth.ozj')).convert('RGB'), float).reshape(-1, 3); e = e[e[:, 1] >= e[:, 0] * .95]; e = e[np.argsort(e.sum(1))]; k = len(e); y = e.mean(0), e[:k // 4].mean(0), e[-k // 6:].mean(0); return a, *(.35 * p + .65 * s * f for p, s, f in zip(x, y, (.95, .6, 1.25)))
    krumi.tones = tones; put(krumi.blade_picture(None), 'RGBA', 'ownlogingrass.ozt')
    for name in ('Logo05.bmd', os.path.join('Wide', 'Logo05.bmd')): m = make(content, name, H); bmd.save(m, os.path.join(folder, name)); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
