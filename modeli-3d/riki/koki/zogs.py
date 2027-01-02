"""zogs.py <Content> <out Content>: the wooden fence of Lorencia (Fence01) of split logs tied with rope.

It stays the game's own fence: the posts and rails are at the same places, as long, as high and as
thick, with the same sag and the same mean colour of old wood.  The posts were square beams and the
rails had three sides; now they are hewn logs with uneven sides, cut ends with rings, cracks along
the grain, and a rope holds every rail on its post.  New picture: ownfence.ozj (wood, cut end, rope).
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import MAP, blur, find
SIZE = 512
WOOD, END, ROPE = (0, .745), (.755, .995), (.755, .995)     # rows of the picture; the cut end is its left part, the rope the right one
rg = np.random.default_rng(21)


def noise(h, w, rows, cols):
    """Smooth noise, seamless from left to right, -1..1."""
    a = rg.normal(size=(rows + 3, cols)); a = np.concatenate([a, a[:, :3]], 1)
    y, x = np.linspace(0, rows, h, endpoint=False), np.linspace(0, cols, w, endpoint=False); i, j = y.astype(int), x.astype(int); s = lambda t: t * t * (3 - 2 * t); u, v = s(y - i)[:, None], s(x - j)[None]
    g = lambda p, q: a[np.ix_(i + p, j + q)]
    return ((g(0, 0) * (1 - v) + g(0, 1) * v) * (1 - u) + (g(1, 0) * (1 - v) + g(1, 1) * v) * u) / 1.6


def picture(folder):
    o = np.asarray(mufiles.read(find(folder, 'tile_wood02.OZJ')).convert('RGB'), float); n = len(o)
    mean = o[int(.19 * n):int(.37 * n)].mean((0, 1))         # the part that the fence shows
    h, w = int(WOOD[1] * SIZE), SIZE; y, x = np.mgrid[0:h, 0:w].astype(float)
    bend = noise(h, w, 9, 3) * 7 + noise(h, w, 4, 2) * 9     # the grain is not straight
    for k in range(6):                                      # knots push it aside
        cx, cy, r = rg.uniform(0, w), rg.uniform(20, h - 20), rg.uniform(5, 10); dx = (x - cx + w / 2) % w - w / 2; dy = y - cy
        bend += np.sign(dy) * r * np.exp(-(dx / (r * 3.2)) ** 2) * np.exp(-np.abs(dy) / (r * 2.2))
    line = lambda rows, cols: (lambda a: a[np.clip((y + bend).astype(int), 0, h - 1), x.astype(int)])(noise(h, w, rows, cols))
    grain = line(170, 9) * .55 + line(90, 7) * .5 + line(36, 6) * .35
    crack = np.clip((line(46, 5) + .35 * noise(h, w, 20, 9) - .95) * 4, 0, 1)
    old = noise(h, w, 6, 7); damp = np.clip(noise(h, w, 7, 5) * 1.3 - .2, 0, 1)[..., None]
    a = np.ones((h, w, 1)) * mean * (1 + .30 * grain + .20 * old)[..., None]
    lit = np.roll(crack, 2, 0); a *= (1 - .80 * crack)[..., None]; a *= (1 + .35 * np.clip(lit - crack, 0, 1))[..., None]
    a = a * (1 - damp * .45) + a * np.array([.84, 1.02, .78]) * damp * .45       # a little green where it stays damp
    sharp = os.path.join(os.path.dirname(os.path.dirname(here)), 'teksturas', MAP, 'tile_wood02.OZJ.webp')
    if os.path.exists(sharp):                               # two boards of the original picture (in its sharper copy), one for each half
        i = Image.open(sharp).convert('RGB'); W, H = i.size; half = h // 2
        boards = [np.asarray(i.crop((0, int(a0 * H), W, int(a1 * H))).resize((w, half + 1), Image.LANCZOS), float)[:half] for a0, a1 in ((.205, .365), (.43, .625))]
        boards = np.concatenate([b * (mean / b.mean((0, 1))) for b in boards] + [boards[1][-1:]] * (h - 2 * half)); blurred = np.stack([blur(boards[..., c], 9) for c in range(3)], 2)
        a = (boards * .75 + blurred * .25) * (a / a.mean((0, 1))) ** .85
    a *= mean / a.mean((0, 1))
    full = np.ones((SIZE, SIZE, 3)) * mean; full[:h] = a
    q = SIZE - h; yy, xx = np.mgrid[0:q, 0:q] / q - .5                            # the cut end: rings and a crack to the middle
    r = np.hypot(xx, yy * 1.06) * (1 + .05 * np.sin(3 * np.arctan2(yy, xx) + 1)); t = np.arctan2(yy, xx)
    ring = np.sin(r * 105 + 2 * noise(q, q, 4, 4)) * .16 - np.clip(1 - np.abs(np.angle(np.exp(1j * (t - .9)))) / .09, 0, 1) * (r > .05) * .55 - np.clip(1 - np.abs(np.angle(np.exp(1j * (t + 2.1)))) / .05, 0, 1) * (r > .18) * .4
    full[h:, :q] = (mean * [1.16, 1.08, .98])[None, None] * (1 + ring + .12 * noise(q, q, 12, 12) - .35 * np.clip((r - .40) * 8, 0, 1))[..., None]
    yy, xx = np.mgrid[0:q, 0:w - q].astype(float); turns = 3; v = (yy / q * turns) % 1                     # the rope: three turns, each of twisted strands
    strand = np.sin((xx / 11 + v * 1.1) * 2 * np.pi); round_ = np.sqrt(np.clip(1 - (v * 2 - 1) ** 2, 0, 1))
    full[h:, q:] = (mean * [.92, .82, .68])[None, None] * ((.22 + .95 * round_) * (1 + .22 * strand) * (1 + .10 * noise(q, w - q, 60, 40)))[..., None]
    return np.clip(full, 0, 255)


class Solid:
    def __init__(self, B): self.B = B; self.V, self.N, self.T, self.F = [], [], [], []

    def point(self, p, n, uv):
        R, o = self.B[:3, :3], self.B[:3, 3]; self.V.append((0, 0, *(R.T @ (p - o)))); self.N.append((0, 0, *(R.T @ detail.unit(n)), 0, 0)); self.T.append(tuple(uv)); return len(self.V) - 1

    def face(self, *t):
        w = lambda k: np.array(self.V[k][2:5]); x, y, z = map(w, t); n = sum(np.array(self.N[k][2:5]) for k in t)
        self.F.append((t if np.cross(y - x, z - x) @ n > 0 else t[::-1],) * 3 + (b'',))

    def log(self, line, across, up, radii, lane, ends, scale=1 / 190.):
        """A log along the points of line: radii[row][side] around the axes across and up; lane = its rows of the picture."""
        sides = len(radii[0]); angle = np.arange(sides + 1) / sides * 2 * np.pi; rows = []; start = rg.random()
        length = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
        ring = lambda j: [line[j] + across * np.cos(a) * radii[j][k % sides] + up * np.sin(a) * radii[j][k % sides] for k, a in enumerate(angle)]
        for j in range(len(line)):
            p = ring(j); row = []
            for k in range(sides + 1):
                e = p[(k + 1) % sides] - p[(k - 1) % sides]; n = np.cross(e, line[min(j + 1, len(line) - 1)] - line[max(j - 1, 0)]); out = p[k] - line[j]; n = detail.unit(n if n @ out > 0 else -n)
                # hewn: between the round light and the light of a flat side
                row.append(self.point(p[k], n, (start + length[j] * scale, lane[0] + (lane[1] - lane[0]) * k / sides)))
            rows.append(row)
        for a, b in zip(rows, rows[1:]):
            for k in range(sides): self.face(a[k], a[k + 1], b[k + 1]); self.face(a[k], b[k + 1], b[k])
        q = SIZE - int(WOOD[1] * SIZE)
        for j in ends:                                      # cut ends, a little domed
            away = detail.unit(line[j] - line[1 if j == 0 else -2]); mid = self.point(line[j] + away * .9, away, (q / SIZE / 2, (END[0] + END[1]) / 2)); big = max(radii[j]); first = len(self.V)
            for k, a in enumerate(angle): self.point(ring(j)[k], away + .35 * detail.unit(ring(j)[k] - line[j]), (q / SIZE * (.5 + .46 * np.cos(a) * radii[j][k % sides] / big), (END[0] + END[1]) / 2 + (END[1] - END[0]) * .48 * np.sin(a) * radii[j][k % sides] / big))
            for k in range(sides): self.face(mid, first + k, first + k + 1)

    def rope(self, centre, axis, across, other, rx, ry, high):
        """Some turns of rope round a post, as one bulging band."""
        sides = 9; q = (SIZE - int(WOOD[1] * SIZE)) / SIZE; rows = []
        for j, (h, out) in enumerate(((-.5, .0), (-.28, 1.), (.28, 1.), (.5, .0))):
            row = []
            for k in range(sides + 1):
                a = k / sides * 2 * np.pi; n = across * np.cos(a) + other * np.sin(a)
                row.append(self.point(centre + axis * h * high + across * np.cos(a) * (rx + out * 1.2) + other * np.sin(a) * (ry + out * 1.2), n + axis * h * 1.2, (q + .012 + (.976 - q) * k / sides, ROPE[0] + (ROPE[1] - ROPE[0]) * (.5 + h))))
            rows.append(row)
        for a, b in zip(rows, rows[1:]):
            for k in range(sides): self.face(a[k], a[k + 1], b[k + 1]); self.face(a[k], b[k + 1], b[k])


def make(content):
    m = bmd.load(find(os.path.join(content, MAP), 'Fence01.bmd')); B = np.array(detail.pose(m)[0]); q = m.meshes[0]; s = Solid(B); X, Y, Z = np.eye(3)
    P = np.array([B[:3] @ [*v[2:5], 1] for v in q.v]); posts, rails = (P[9:17], P[26:34]), (P[:9], P[17:26])
    if abs(posts[0][:, 2].max() - posts[1][:, 2].max()) > 1 or len(P) != 34: raise SystemExit('another fence')
    uneven = lambda rows, sides, r, much: r * (1 + rg.normal(0, much, sides))[None] * (1 + rg.normal(0, much * .35, (rows, sides)))
    for k, p in enumerate(posts):
        c = (p.min(0) + p.max(0)) / 2; low, high = p[:, 2].min(), p[:, 2].max(); heights = np.array([low, low + 22, low + 52, low + 80, high - 1.5, high])
        lean = rg.normal(0, .9, 2); line = np.array([[c[0] + lean[0] * (h - low) / 100, c[1] + lean[1] * (h - low) / 100, h] for h in heights])
        r = uneven(len(heights), 8, 7.9, .075); r[0] *= 1.10; r[-1] *= .84
        s.log(line, X, Y, r, (.005 + .3725 * k, .3675 + .3725 * k), (-1,))
    for k, p in enumerate(rails):
        top = p[[1, 3, 4]] * .36 + p[[0, 2, 5]] * .32 + p[[6, 7, 8]] * .32; top = top[np.argsort(top[:, 0])]       # the line through the three places of the original
        xs = np.linspace(top[0, 0] - 7, top[-1, 0] + 7, 8); mid = top[1, 0]
        sag = lambda a, x: np.interp(x, top[:, 0], top[:, a]); soft = lambda a, x: np.mean([sag(a, np.clip(x + d, top[0, 0], top[-1, 0])) for d in (-24, -12, 0, 12, 24)])
        line = np.array([[x, soft(1, x) + rg.normal(0, .25), soft(2, x) + rg.normal(0, .25)] for x in xs])
        r = uneven(len(xs), 7, 4.9, .11); r[0] *= .86; r[-1] *= .86
        s.log(line, Y, Z, r, (.02 + .3725 * k, .32 + .3725 * k), (0, -1))
        for p2 in posts:
            c = (p2.min(0) + p2.max(0)) / 2; i = np.abs(xs - c[0]).argmin(); at = np.array([c[0], (c[1] + line[i, 1]) / 2, line[i, 2] + rg.normal(0, .4)])
            s.rope(at, detail.unit(Z + X * rg.normal(0, .12)), X, Y, 8.6, 8.9 + abs(line[i, 1] - c[1]) / 2, 9.5 if k else 8.5)
    q.v, q.n, q.t, q.f, q.file = s.V, s.N, s.T, s.F, 'ownfence.jpg'
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    m = make(content); bmd.save(m, os.path.join(folder, 'Fence01.bmd')); print('Fence01', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
    mufiles.write(Image.fromarray(picture(os.path.join(content, MAP)).round().astype(np.uint8)), os.path.join(folder, 'ownfence.ozj'))
