"""komplekti.py <Content> <drawings> <out>: the three dragon sets as new models, made on the bodies of
three of the game's own sets (their files stay as they are). -> <out>/*.bmd and pictures as .png"""
import glob, os, shutil, sys
import numpy as np
from PIL import Image, ImageFilter
from forma import *
from lapa import Stuff, eye, page, scaled, smooth
import mufiles

REDRAWN = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'teksturas')      # the old pictures, sharper
CHILD = {3: 4, 4: 5, 10: 11, 11: 12, 26: 27, 27: 28, 35: 36, 36: 37, 28: 29, 37: 38}


def cover(q, bones, size):
    """Where each spot of the mesh's picture lies on the figure: (h, w, 3) points, (h, w) bones, (h, w) filled."""
    w, h = size
    P, B, F = np.zeros((h, w, 3)), np.zeros((h, w), int), np.zeros((h, w), bool)
    points = np.array([bones[v[0]][:3] @ [*v[2:5], 1] for v in q.v])
    for f in q.f:
        t = np.array([q.t[k] for k in f[2]]) * [w, h]
        t -= np.floor(t.mean(0) / [w, h]) * [w, h]
        p = points[list(f[0])]
        lo, hi = np.floor(t.min(0) - 1.5).astype(int), np.ceil(t.max(0) + 1.5).astype(int)
        x, y = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1))
        a, b = t[1] - t[0], t[2] - t[0]
        d = a[0] * b[1] - a[1] * b[0]
        if abs(d) < 1e-9:
            continue
        rx, ry = x + .5 - t[0][0], y + .5 - t[0][1]
        k1, k2 = (rx * b[1] - ry * b[0]) / d, (a[0] * ry - a[1] * rx) / d
        e = 1.5 / max(np.sqrt(abs(d)), 1)
        inside = (k1 > -e) & (k2 > -e) & (k1 + k2 < 1 + e)
        x, y = x[inside] % w, y[inside] % h
        P[y, x] = p[0] + k1[inside][:, None] * (p[1] - p[0]) + k2[inside][:, None] * (p[2] - p[0])
        B[y, x] = q.v[f[0][0]][0]
        F[y, x] = True
    return P, B, F


def wrapped(P, B, bones, wide):
    """Coordinates for the scales: around each limb and down along it."""
    u, v = np.zeros(B.shape), np.zeros(B.shape)
    for b in np.unique(B):
        m = B == b
        p = P[m]
        if b in CHILD:
            o, axis = bones[b][:3, 3], bones[CHILD[b]][:3, 3] - bones[b][:3, 3]
            axis = axis / np.linalg.norm(axis)
            side = np.array([1., 0, 0]) - axis[0] * axis
            side /= np.linalg.norm(side)
            front = np.cross(axis, side)
            r = p - o
            a, down, R, k = np.arctan2(r @ side, r @ front), r @ axis, 7., .8
        else:
            a, down, R, k = np.arctan2(p[:, 0], -p[:, 1]), -p[:, 2], (10. if b in (20, 22) else 15.), 1.
        w = wide * k
        n = max(4, round(2 * np.pi * R / w))
        u[m], v[m] = a / (2 * np.pi) * n + .5, down / w
    return u, v


def repaint(stuff, picture, q, bones, trim, wide=4.6, most=512):
    """The old picture in the new stuff: its bright lines become bronze, the rest steel scales; its light and dark stay."""
    k = min(most // max(picture.size), 8)
    if k >= 1:
        picture = picture.resize((picture.width * k, picture.height * k), Image.LANCZOS)
    else:
        picture = picture.resize((picture.width * most // max(picture.size), picture.height * most // max(picture.size)), Image.LANCZOS)
    old = np.asarray(picture.convert('RGB'), float) / 255
    level = old @ [.3, .59, .11]
    around = np.asarray(Image.fromarray((level * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(max(picture.size) / 24)), float) / 255
    P, B, F = cover(q, bones, picture.size)
    u, v = wrapped(P, B, bones, wide)
    steel = scaled(stuff, u, v)
    yy, xx = np.mgrid[0:picture.height, 0:picture.width] / 150.
    bronze = stuff.at(stuff.bronze, xx, yy)
    m = trim(old, level)
    m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2)), float) / 255
    relief = ((level + .06) / (around + .06)).clip(.45, 1.7)
    inside = level[m > .5].mean() if (m > .5).any() else .5
    c = steel * (1.18 * relief ** .55)[..., None] * (1 - m[..., None])
    c += bronze * (1.05 * ((level + .05) / (inside + .05)).clip(.3, 1.45))[..., None] * m[..., None]
    out = Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8))
    return out


def beyond(points, bones, b):
    """How far the points lie from the line of their limb."""
    o = bones[b][:3, 3]
    axis = bones[CHILD[b]][:3, 3] - o
    axis = axis / np.linalg.norm(axis)
    r = points - o
    return np.linalg.norm(r - (r @ axis)[:, None] * axis, axis=1).max()


def gold(old, level):               # orange or yellow lines on something dark or blue
    r, g, b = old[..., 0], old[..., 1], old[..., 2]
    return smooth(r - b, .14, .22) * smooth(level, .20, .30)


def gold_on_red(old, level):
    r, g, b = old[..., 0], old[..., 1], old[..., 2]
    return smooth(g / (r + .02), .52, .68) * smooth(level, .22, .34) * smooth(g - b, .03, .10)


def gold_on_pink(old, level):
    r, g, b = old[..., 0], old[..., 1], old[..., 2]
    return smooth(g - b, -.02, .08) * smooth(level, .30, .42)


class Set:
    light = np.array([1.05, .62, .22])

    def __init__(self, content, folder, drawings, out, tag, trim):
        self.src, self.out, self.tag, self.trim = os.path.join(content, 'set', folder), out, tag, trim
        self.content, self.stuff = content, Stuff(drawings)
        self.count = {}

    def picture(self, name):
        stem, ext = os.path.splitext(name.lower())
        sets = os.path.dirname(self.src)
        for folder in [self.src, os.path.join(sets, '21-GreatDragon')] + sorted(glob.glob(sets + '/*-*')):      # some borrow from another set
            for f in os.listdir(folder):
                if f.lower() == stem + ('.ozj' if ext == '.jpg' else '.ozt'):
                    return os.path.join(folder, f)

    def surface(self, start, way):
        """The first spot of the body met from the start."""
        start, way = np.array(start, float), np.array(way, float)
        best = None
        for q in self.body.meshes:
            if q.file.lower().startswith('hide'):
                continue
            P = np.array([self.bones[v[0]][:3] @ [*v[2:5], 1] for v in q.v])
            for f in q.f:
                a, b, c = P[list(f[0])]
                e, g = b - a, c - a
                h = np.cross(way, g)
                d = e @ h
                if abs(d) < 1e-9:
                    continue
                s = start - a
                u = s @ h / d
                k = np.cross(s, e)
                v, t = way @ k / d, g @ k / d
                if u >= 0 and v >= 0 and u + v <= 1 and t > 0 and (best is None or t < best):
                    best = t
        return start + way * best if best is not None else None

    def piece(self, kind, shapes=(), eyes=(), drop=None, keep=('hide', 'level_', 'skin_', 'gloves_03')):
        """One worn piece: the old body repainted, less the faces that drop(points, bone, picture) names, and the new shapes [(shape, choose bone)]."""
        path = glob.glob(os.path.join(self.src, kind + 'Male*.bmd'))[0]
        m = bmd.load(path)
        bones = self.bones = pose(m)
        for q in m.meshes:
            if drop and not q.file.lower().startswith('hide'):
                P = np.array([bones[v[0]][:3] @ [*v[2:5], 1] for v in q.v])
                q.f = [f for f in q.f if not drop(P[list(f[0])], q.v[f[0][0]][0], q.file.lower())]
            stem = os.path.splitext(q.file)[0].lower()
            found = self.picture(q.file)
            if stem.startswith(keep):
                shutil.copyfile(found, os.path.join(self.out, os.path.basename(found)))
                continue
            if stem.endswith('_r'):                             # added light: the same picture as embers
                a = np.asarray(mufiles.read(found).convert('RGB'), float) / 255
                glow = Image.fromarray((np.clip((a @ [.3, .59, .11])[..., None] * self.light, 0, 1) * 255).astype(np.uint8))
                q.file = 'own' + self.tag + stem.replace('_', '')[:-1] + '_R.jpg'
                glow.resize((glow.width * 2, glow.height * 2), Image.LANCZOS).save(os.path.join(self.out, q.file[:-4] + '.png'))
                continue
            name = 'own' + self.tag + kind.lower() + ('b' if q.file.lower().endswith('tga') else '')
            old = mufiles.read(found)
            sharp = os.path.join(REDRAWN, os.path.relpath(found, self.content) + '.webp')
            sharp = Image.open(sharp).convert(old.mode) if os.path.exists(sharp) else old
            new_picture = repaint(self.stuff, sharp, q, bones, self.trim)
            if q.file.lower().endswith('tga'):
                new_picture.putalpha(old.getchannel('A').resize(new_picture.size, Image.LANCZOS))
                q.file = name + '.tga'
            else:
                q.file = name + '.jpg'
            new_picture.save(os.path.join(self.out, name + '.png'))
        m.meshes = [q for q in m.meshes if q.f]
        self.body = m
        shapes = shapes(self) if callable(shapes) else shapes
        for shape, choose, file, size in [(s, c, 'ownpukis.jpg', SIZE) for s, c in shapes] + [(s, c, 'ownacs_R.jpg', (64, 64)) for s, c in eyes]:
            choose = choose if callable(choose) else (lambda p, b=choose: b)
            for q in m.meshes:
                if q.file == file:                              # one mesh for one picture
                    extra = mesh(shape, bones, choose, file, q.tex, size)
                    a, b, c = len(q.v), len(q.n), len(q.t)
                    q.v += extra.v
                    q.n += extra.n
                    q.t += extra.t
                    q.f += [(tuple(i + a for i in f[0]), tuple(i + b for i in f[1]), tuple(i + c for i in f[2]), b'') for f in extra.f]
                    break
            else:
                m.meshes.append(mesh(shape, bones, choose, file, len(m.meshes), size))
        for i, q in enumerate(m.meshes):
            q.tex = i
        m.name = self.tag + kind
        name = '%s%s01.bmd' % (kind, self.tag.capitalize())
        bmd.save(m, os.path.join(self.out, name))
        self.count[kind] = sum(len(q.f) for q in m.meshes)
        return m


if __name__ == '__main__':
    import veidi
    content, drawings, out = sys.argv[1:4]
    os.makedirs(out, exist_ok=True)
    s = Stuff(drawings)
    page(s, os.path.join(out, 'ownpukis.png'))
    eye(s, os.path.join(out, 'ownacs_R.png'))
    for make in (veidi.knight, veidi.wizard, veidi.elf):
        if len(sys.argv) < 5 or make.__name__ in sys.argv[4:]:
            print(make.__name__, make(content, drawings, out).count)
