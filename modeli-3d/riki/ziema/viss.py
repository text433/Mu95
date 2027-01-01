"""viss.py <Content> <modeli-3d>: Santa, the Christmas tree, the gnome hat and the sack of hats.

Santa is the game's own Cursed King (the red robe, the white hair, its bones and moves)
with a hat, a beard and a belt in place of the crown; the rest is made here from nothing.
Writes modeli-3d/spele/Content/... , which game.py puts into the game.
"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [os.path.dirname(HERE), os.path.join(os.path.dirname(HERE), 'viss')]
import bmd
from mufiles import write
CONTENT, OURS = sys.argv[1:3]
OUT = os.path.join(OURS, 'spele', 'Content')
rng = np.random.default_rng(24)

# ---- pictures ----------------------------------------------------------------------------
# One 256 px sheet of materials, 4 x 4 cells.
CELLS = dict(red=(0, 0), fur=(1, 0), leather=(2, 0), gold=(3, 0), bark=(0, 1), sack=(1, 1), skin=(2, 1), beard=(3, 1),
             blue=(0, 2), green=(1, 2), orange=(2, 2), dark=(3, 2), star=(0, 3), rope=(1, 3))
BASE = dict(red=(176, 24, 26), fur=(238, 238, 242), leather=(46, 32, 24), gold=(236, 180, 58), bark=(92, 62, 40), sack=(158, 116, 68),
            skin=(226, 168, 140), beard=(240, 240, 244), blue=(40, 90, 210), green=(40, 130, 60), orange=(232, 120, 30), dark=(24, 20, 20),
            star=(255, 222, 110), rope=(214, 180, 104))


def noise(n, smooth, strength):
    a = rng.normal(size=(n, n))
    im = Image.fromarray(((a - a.min()) / np.ptp(a) * 255).astype('u1')).filter(ImageFilter.GaussianBlur(smooth))
    a = np.asarray(im).astype(float)
    return (a - a.mean()) / (a.std() + 1e-6) * strength


def sheet():
    im = np.zeros((256, 256, 3))
    for name, (cx, cy) in CELLS.items():
        rough = {'fur': 11, 'beard': 9, 'red': 7, 'sack': 13, 'bark': 16, 'leather': 6}.get(name, 4)
        cell = np.array(BASE[name], float)[None, None] + noise(64, 1.1 if name in ('fur', 'beard') else .8, rough)[..., None]
        if name == 'beard':      # locks that hang down
            cell += (np.sin(np.arange(64) * .9 + noise(64, 5, 1.2)) * 13)[..., None]
        if name in ('red', 'sack'):      # the weave
            cell += ((np.add.outer(np.arange(64), np.arange(64)) % 4 < 2) * 8 - 4)[..., None]
        if name == 'bark':
            cell += (np.sin(np.arange(64) * .6) * 12)[None, :, None]
        im[cy * 64:cy * 64 + 64, cx * 64:cx * 64 + 64] = cell
    return Image.fromarray(im.clip(0, 255).astype('u1'))


def uv(cell, u, v):
    x, y = CELLS[cell]
    return (x + .06 + .88 * u) / 4, (y + .06 + .88 * v) / 4


def needles():
    """One branch skirt: needles that hang over an uneven lower edge. Drawn large, then made smaller."""
    S = 4
    im = Image.new('RGBA', (256 * S, 128 * S), (26, 62, 34, 0))
    d = ImageDraw.Draw(im)
    for row in range(13):
        y = row * 8.6 * S - 8 * S
        light = .62 + .5 * row / 12
        for _ in range(330):
            x, a = rng.uniform(0, 256 * S), rng.normal(0, .42)
            n = rng.uniform(13, 27) * S
            c = np.array([38, 92, 48]) * light * rng.uniform(.7, 1.25)
            for off in (-256 * S, 0, 256 * S):
                d.line([(x + off, y), (x + off + np.sin(a) * n, y + np.cos(a) * n)], fill=(*c.clip(0, 255).astype(int), 255), width=int(1.5 * S))
    return im.resize((256, 128), Image.LANCZOS)


def robe():
    """The king's robe as a coat of Santa: fur for the gold trim, the black cloth red, skin for the dead face."""
    src = Image.open(os.path.join(OURS, 'teksturas/monster/49-CursedKing/king09.OZJ.webp')).convert('RGB').resize((512, 512), Image.LANCZOS)
    a = np.asarray(src).astype(float)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    gold = (r > 105) & (g > 62) & (b < .62 * g) & (r < 2.3 * g)
    wide = np.asarray(Image.fromarray((gold * 255).astype('u1')).filter(ImageFilter.GaussianBlur(6))).astype(float)
    fur = np.clip((wide - 26) / 30, 0, 1)
    y, x = np.mgrid[:512, :512]
    lum = a.mean(-1)
    # dark cloth between the trims, and the shadows, become red cloth with the same folds
    red = np.stack([64 + lum * 1.25, 8 + lum * .16, 10 + lum * .17], -1)
    grey = np.ptp(a, axis=-1) < 42
    hair = grey & (lum > 88)
    cloth = ~hair
    hands = (y > 285) & (y < 478) & ((x < 105) | (x > 405))
    face = (x > 258) & (x < 350) & (y < 76)
    cloth &= ~hands & ~face
    a[cloth] = red[cloth]
    bright = np.array([232, 232, 238])[None, None] + noise(512, 1.6, 12)[..., None]
    fur[hands | face] = 0
    hem = np.clip((y - 476) / 6, 0, 1) * (np.abs(x - 256) < 200)
    front = np.clip(1 - (np.abs(x - 299) - 9) / 3, 0, 1) * (y > 118)
    for mask in (fur, hem, front):
        a = a * (1 - mask[..., None]) + bright * mask[..., None]
    skin = np.stack([88 + lum * .62, 54 + lum * .52, 42 + lum * .47], -1)
    # white locks beside the face stay white
    k = np.clip(1 - (np.hypot((x - 300) / 31, (y - 36) / 40) - .85) / .2, 0, 1)[..., None]
    a = a * (1 - k) + skin * k
    for cx in (284, 317):       # rosy cheeks
        k = np.clip(1 - np.hypot(x - cx, y - 46) / 11, 0, 1)[..., None] * .55
        a = a * (1 - k) + np.array([222, 92, 84]) * k
    a[hands] = skin[hands]
    return Image.fromarray(a.clip(0, 255).astype('u1'))


# ---- shapes ------------------------------------------------------------------------------
class Mesh:
    def __init__(self, file):
        self.file, self.v, self.n, self.t, self.f, self.bone = file, [], [], [], [], []

    def grid(self, points, cell, bone=0, wrap=True, repeat=1, uvs=None):
        """Rows of points joined into a surface; lit smoothly."""
        P = np.asarray(points, float)
        rows, cols = P.shape[:2]
        N = np.zeros_like(P)
        right = np.roll(P, -1, 1) - np.roll(P, 1, 1) if wrap else np.gradient(P, axis=1)
        down = np.gradient(P, axis=0) if rows > 1 else np.zeros_like(P)
        N = np.cross(right, down)
        N /= np.linalg.norm(N, axis=-1, keepdims=True) + 1e-9
        centre = P.reshape(-1, 3).mean(0)
        if ((P - centre) * N).sum() < 0:
            N, flip = -N, True
        else:
            flip = False
        if wrap and uvs is None: repeat = max(1, cols // 4) * 2 if cols % 4 == 0 else cols if cols % 2 == 0 else 1     # a whole number of points each, or the picture folds between two
        o, ot = len(self.v), len(self.t)
        self.v += list(P.reshape(-1, 3)); self.n += list(N.reshape(-1, 3)); self.bone += [bone] * (rows * cols)
        for i in range(rows):
            for j in range(cols + 1):
                u, v = j / cols * repeat, i / max(1, rows - 1)
                if uvs is not None: self.t.append((u, uvs[0] + (uvs[1] - uvs[0]) * v)); continue
                u = abs((u + 1) % 2 - 1) if repeat > 1 else u
                self.t.append(uv(cell, u, v))
        for i in range(rows - 1):
            for j in range(cols if wrap else cols - 1):
                k = (j + 1) % cols
                q = [(i * cols + j, i * (cols + 1) + j), (i * cols + k, i * (cols + 1) + j + 1), ((i + 1) * cols + k, (i + 1) * (cols + 1) + j + 1), ((i + 1) * cols + j, (i + 1) * (cols + 1) + j)]
                for t in ((0, 1, 2), (0, 2, 3)):
                    t = t if flip else t[::-1]
                    self.f.append([(o + q[m][0], o + q[m][0], ot + q[m][1]) for m in t])

    def ball(self, at, radius, cell, bone=0, rows=5, cols=8):
        a, b = np.linspace(0, np.pi, rows + 1), np.arange(cols) * 2 * np.pi / cols
        ring = np.stack([np.outer(np.sin(a), np.cos(b)), np.outer(np.sin(a), np.sin(b)), np.outer(np.cos(a), np.ones(cols))], -1)
        self.grid(ring * radius + np.asarray(at), cell, bone)

    def record(self, tex, W=None):
        """In the coordinates of each point's bone, as the game wants them."""
        q = bmd.Record()
        q.tex, q.file = tex, self.file
        I = [np.linalg.inv(m) for m in W] if W else None
        q.v = [(b, 0, *((I[b] @ [*p, 1])[:3] if I else p)) for p, b in zip(self.v, self.bone)]
        q.n = [(b, 0, *(I[b][:3, :3] @ n if I else n), i, 0) for i, (n, b) in enumerate(zip(self.n, self.bone))]
        q.t = [tuple(t) for t in self.t]
        q.f = [tuple(tuple(c[k] for c in f) for k in range(3)) for f in self.f]
        return q


def ring(c, r, n, axis=(0, 0, 1), ruffle=0, turn=0):
    axis = np.asarray(axis, float) / np.linalg.norm(axis)
    x = np.cross((0, 1, 0), axis); x /= np.linalg.norm(x)
    y = np.cross(axis, x)
    a = np.arange(n) * 2 * np.pi / n + turn
    rx, ry = (r, r) if np.isscalar(r) else r
    k = 1 + ruffle * np.cos(a * n / 2)
    return np.asarray(c) + np.outer(np.cos(a) * rx * k, x) + np.outer(np.sin(a) * ry * k, y)


def hat(mesh, base, r, bone=0, back=1., n=16):
    """A pointed hat with a fur band, its end hanging down behind with a ball on it. r: across, along."""
    base = np.asarray(base, float)
    R = max(np.atleast_1d(r))
    path = np.array([(0, 0, 0), (0, .1, .55), (.03, .42, 1.1), (.08, 1.0, 1.42), (.14, 1.55, 1.28), (.2, 1.86, .8), (.23, 1.94, .42)]) * [1, back, 1] * R + base
    size = [1, .93, .74, .5, .32, .18, .1]
    along = np.gradient(path, axis=0)
    mesh.grid([ring(p, np.asarray(r) * s, n, d) for p, s, d in zip(path, size, along)], 'red', bone, repeat=4)
    band = []
    for a in np.linspace(0, 2 * np.pi, 7):
        band.append(ring(base + [0, 0, R * .04 + .17 * R * np.sin(a)], np.asarray(r) * 1.07 + .13 * R * np.cos(a), n))
    mesh.grid(band, 'fur', bone, repeat=4)
    mesh.ball(path[-1] - [0, 0, .12 * R], .27 * R, 'fur', bone, 6, 9)


def bones_of(m, act=0, key=0):
    W = []
    for b in m.bones:
        M = np.eye(4)
        if not b.dummy:
            (cx, cy, cz), (sx, sy, sz) = np.cos(b.act[act][1][key]), np.sin(b.act[act][1][key])
            M[:3, :3] = [[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx], [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx], [-sy, cy * sx, cy * cx]]
            M[:3, 3] = b.act[act][0][key]
            if b.parent >= 0: M = W[b.parent] @ M
        W.append(M)
    return W


def still(name, records):
    m = bmd.Record()
    m.name, m.meshes = name, records
    a = bmd.Record(); a.keys, a.lock, a.pos = 1, 0, []
    b = bmd.Record(); b.dummy, b.name, b.parent, b.act = 0, name, -1, [([(0., 0., 0.)], [(0., 0., 0.)])]
    m.actions, m.bones = [a], [b]
    return m


def put(m, folder, name, pictures):
    folder = os.path.join(OUT, folder)
    os.makedirs(folder, exist_ok=True)
    bmd.save(m, os.path.join(folder, name + '.bmd'))
    for file, im in pictures.items(): write(im, os.path.join(folder, file))
    print(name, sum(len(q.f) for q in m.meshes), 'faces')


# ---- the four ----------------------------------------------------------------------------
def santa(materials):
    m = bmd.load(os.path.join(CONTENT, 'monster/49-CursedKing/Monster49.bmd'))
    W = bones_of(m)
    HEAD = 20
    body = m.meshes[0]
    P = np.array([(W[v[0]] @ [*v[2:5], 1])[:3] for v in body.v])
    # the two horns go; they are the dark strip in the corner of the picture
    T = np.array(body.t)
    horn = lambda f: all(T[t][0] < .05 and T[t][1] < .33 for t in f[2])
    body.f = [f for f in body.f if not horn(f)]
    # a belly, and a coat that does not drag behind
    for i, v in enumerate(body.v):
        name = m.bones[v[0]].name
        if 'Arm' in name or 'Hand' in name or 'Finger' in name or 'Head' in name or 'Clav' in name or 'Box' in name: continue
        p = P[i].copy()
        k = np.exp(-((p[2] - 112) / 26) ** 2)
        p[0] *= 1 + .38 * k
        p[1] = p[1] * (1 + .30 * k) - 7 * k * (p[1] < 4)
        if p[1] > 30: p[1] = 30 + (p[1] - 30) * .25
        P[i] = p
        body.v[i] = (*v[:2], *(np.linalg.inv(W[v[0]]) @ [*p, 1])[:3])
    body.file = 'ownsanta.jpg'
    extra = Mesh('ownxmas.jpg')
    hat(extra, W[HEAD][:3, 3] + [0, -1.5, 15.5], (10.6, 12.6), HEAD)
    # the beard: a tongue from ear to ear down to the belly, in front of the coat
    face = W[HEAD][:3, 3] + [0, 0, 0]
    rows = []
    for t in np.linspace(0, 1, 7):
        w = 9.6 * (1 - t ** 2.2) ** .5 + .6
        a = np.linspace(-1, 1, 9)
        z = 6.5 - 38 * t - 2.5 * np.cos(a * np.pi) * (1 - t) * .9
        depth = -8.5 - 8.5 * np.sqrt(np.clip(1 - a * a, 0, 1)) * (1 - .35 * t) - 2.2 * np.sin(t * np.pi)
        rows.append(np.stack([a * w, depth + 1.5, z * np.ones(9)], -1) + face)
    extra.grid(rows, 'beard', HEAD, wrap=False)
    for side in (-1, 1):        # the moustache
        extra.grid([ring(face + [side * x, -16.6 + .1 * x * x * .5, 4.4 - .22 * x], r, 6, (side, 0, -.3)) for x, r in ((0, 1.7), (3, 2.2), (6, 1.5), (8.5, .3))], 'fur', HEAD)
    # the belt around the belly
    spine = 17
    around = P[[i for i, v in enumerate(body.v) if 96 < P[i][2] < 122 and not any(s in m.bones[v[0]].name for s in ('Arm', 'Hand', 'Finger', 'Box'))]]
    lo, hi = around.min(0), around.max(0)
    centre, half = (lo + hi) / 2, (hi - lo) / 2 + 1.2
    belt = [ring((centre[0], centre[1], z), (half[0] + g, half[1] + g), 20) for z, g in ((104, -1), (105, .6), (111, .6), (112, -1))]
    extra.grid(belt, 'leather', spine, repeat=6)
    front = np.array([centre[0], centre[1] - half[1] - 1.2, 108])
    extra.grid([[front + [x * s, -.6 * (s < 1), z * s] for x, z in ((-6, -5), (6, -5), (6, 5), (-6, 5))] for s in (1, .55)], 'gold', spine)
    m.meshes = [body, extra.record(1, W)]
    m.name = 'Santa01'
    put(m, 'npc/Santa', 'Santa01', {'ownsanta.ozj': robe(), 'ownxmas.ozj': materials})
    with open(os.path.join(OUT, 'npc/Santa/npc.toml'), 'w') as f:
        f.write('# Files of this folder answer for those of Data/Npc/Santa.\nsource = "Npc/Santa"\nname = "Santa Claus"\n')


def tree(materials):
    green, rest = Mesh('ownneedles.tga'), Mesh('ownxmas2.jpg')
    H, n = 620, 20
    rest.grid([ring((0, 0, z), r, 10) for z, r in ((0, 17), (110, 14), (500, 5))], 'bark', repeat=4)
    tiers, balls = 9, 0
    for i in range(tiers):
        k = i / (tiers - 1)
        low, high = 78 + 455 * k ** .93, 78 + 455 * k ** .93 + 150 - 62 * k
        r = 172 * (1 - k) ** .86 + 26
        turn = i * .37
        a = np.arange(n) * 2 * np.pi / n + turn
        wave = 1 + .09 * np.cos(a * n / 2) + .05 * np.sin(a * 3 + i)
        drop = 15 * np.cos(a * n / 2) * (1 - .5 * k)
        rows = []
        for t in (0, .35, .7, 1):
            rr = (4 + (r - 4) * t ** .85) * (1 + (wave - 1) * t)
            rows.append(np.stack([np.cos(a) * rr, np.sin(a) * rr, high + (low - high) * t ** 1.25 + drop * t], -1))
        green.grid(rows, None, repeat=max(2, round(r / 42)), uvs=(.02, .98))
        # glass balls at the ends of the branches
        for j in range(max(3, round(r / 21))):
            b = j * 2 * np.pi / max(3, round(r / 21)) + i * 1.1
            rest.ball((np.cos(b) * r * .97, np.sin(b) * r * .97, low + 3), 8.5 - 2.5 * k, ('red', 'gold', 'blue', 'orange')[(i + j) % 4], rows=4, cols=7)
            balls += 1
    # the star
    top, pts = H + 18, []
    for j in range(10):
        b, r = np.pi / 2 + j * np.pi / 5, (36, 15)[j % 2]
        pts.append((np.cos(b) * r, np.sin(b) * r))
    for s in (-7, 7):
        rest.grid([[(0, s, top)] * 10, [(x, 0, top + z) for x, z in pts]], 'star')
    # presents under it
    for x, y, w, h, paper, band, turn in ((120, -95, 58, 46, 'red', 'gold', .3), (-118, -88, 50, 60, 'blue', 'fur', -.4), (20, -150, 46, 36, 'green', 'red', .1), (-45, -140, 38, 50, 'orange', 'fur', .5)):
        c, s = np.cos(turn), np.sin(turn)
        box = lambda w, z0, z1, thin=1: [[(x + c * a * w / 2 - s * b * w * thin / 2, y + s * a * w / 2 + c * b * w * thin / 2, z) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for z in (z0, z1)]
        for cell, sides in ((paper, box(w, 0, h)), (band, box(w * 1.02, 0, h * 1.015, .18))):
            rest.grid(sides, cell)
            lid = np.array(sides[1]); rest.grid([lid, [lid.mean(0)] * 4], cell)
        lid = np.array(box(w * 1.02, 0, h * 1.02, .18)[1]); lid = (lid - [x, y, 0]) @ np.array([[0, 1, 0], [-1, 0, 0], [0, 0, 1]]) + [x, y, 0]
        rest.grid([lid, [lid.mean(0)] * 4], band)
        for side in (-1, 1): rest.ball((x + side * 7, y, h + 5), 7, band, rows=4, cols=6)
    # the light falls from above, and those who look stand below: the balls and the presents lean to it
    N = np.array(rest.n) + [0, 0, .95]
    rest.n = list(N / (np.linalg.norm(N, axis=1, keepdims=True) + 1e-9))
    put(still('XmasTree01', [green.record(0), rest.record(1)]), 'map/00-Lorencia/objects', 'XmasTree01', {'ownneedles.ozt': needles(), 'ownxmas2.ozj': materials})
    print(balls, 'balls')


def item(number, name, mesh):
    folder = 'item/14-potions/%d' % number
    put(still(name, [mesh.record(0)]), folder, name, {mesh.file.replace('.jpg', '.ozj'): MATERIALS})
    with open(os.path.join(OUT, folder, 'item.toml'), 'w') as f:
        f.write('# Files of this folder answer for those of Data/Item/14-potions/%d.\nsource = "Item/14-potions/%d"\n' % (number, number))


def items():
    h = Mesh('ownhat.jpg')
    hat(h, (0, -4, 3), (11, 11), back=.75)
    item(110, 'GnomeHat01', h)
    s = Mesh('ownsack.jpg')
    a = np.linspace(0, 1, 9)
    rows = [ring((0, 0, z), r, 14, ruffle=f) for z, r, f in ((0, 3, 0), (.6, 11, 0), (5, 14.5, 0), (12, 14, 0), (18, 9.5, .03), (21, 4.6, .08), (24, 8, .12), (26, 9, .15))]
    s.grid(rows, 'sack', repeat=4)
    s.grid([ring((0, 0, 21 + 1.5 * np.sin(b)), 5.4 + 1.3 * np.cos(b), 12) for b in np.linspace(0, 2 * np.pi, 6)], 'rope', repeat=4)
    hat(s, (1, 1, 23), (6, 6), back=.8, n=10)
    item(111, 'HatSack01', s)


def lamp():
    """Left: a lamp, white in the middle, round edge. Right: the glow around it, for adding."""
    y, x = np.mgrid[:64, :64]
    d = np.hypot(x - 31.5, y - 31.5) / 31.5
    a = np.zeros((64, 128, 4))
    a[:, :64, :3] = (178 + 77 * np.clip(1.15 - 1.5 * np.hypot(x - 26, y - 25) / 31.5, 0, 1))[..., None]
    a[:, :64, 3] = np.clip((1 - d) * 9, 0, 1) * 255
    a[:, 64:, :3] = (np.clip(1 - d, 0, 1) ** 2.1 * 255)[..., None]
    a[:, 64:, 3] = 255
    write(Image.fromarray(a.astype('u1'), 'RGBA'), os.path.join(OUT, 'map/00-Lorencia/terrain/ownlamp.ozt'))


MATERIALS = sheet()
if __name__ == '__main__':
    santa(MATERIALS)
    tree(MATERIALS)
    items()
    lamp()
