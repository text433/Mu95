"""komplekti.py <Content> <drawings> <out>: the three dragon sets as new models, made on the bodies of
three of the game's own sets (their files stay as they are). -> <out>/*.bmd and pictures as .png"""
import glob, os, shutil, sys
import numpy as np
from PIL import Image, ImageFilter
from forma import *
from lapa import LOOKS, Stuff, blurred, eye, page, smooth
import mufiles

REDRAWN = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'teksturas')      # the old pictures, sharper
CHILD = {3: 4, 4: 5, 10: 11, 11: 12, 26: 27, 27: 28, 35: 36, 36: 37, 28: 29, 37: 38}


def repaint(stuff, picture, trim, most=512):
    """The old picture in the colours of the class: its bright lines become the metal of the rims, the rest is
    darker than the plates that lie on it. Its folds stay."""
    k = most / max(picture.size)
    picture = picture.convert('RGB').resize((round(picture.width * k), round(picture.height * k)), Image.LANCZOS)
    old = np.asarray(picture, float) / 255
    level = old @ [.3, .59, .11]
    calm = np.asarray(picture.filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.GaussianBlur(1.6)), float) @ [.3, .59, .11] / 255      # without its grain
    m = blurred(trim(old, level), .9)
    m = smooth(m, .35, .65)
    dark = calm * (1 - m) + np.median(calm) * m                                  # the light of the cloth alone, without its lines
    around = blurred(dark, 30)
    relief = ((dark + .04) / (around + .04)).clip(.4, 2.2)
    wide = ((around + .05) / (np.median(around) + .05)).clip(.6, 1.6)
    c = stuff.look.body * relief ** .7 * wide ** .3
    c = c * (1 - .60 * np.clip(blurred(m, 5) * 1.6, 0, 1))                       # dark beside the metal
    inside = level[m > .5].mean() if (m > .5).any() else .5
    metal = .58 * ((level + .03) / (inside + .03)).clip(.3, 1.6)
    c = stuff.plate(np.clip(c, 0, 1)) * (1 - m[..., None]) + stuff.trim(np.clip(metal, 0, 1)) * m[..., None]
    return Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8))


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
    def __init__(self, content, folder, drawings, out, tag, trim, look):
        self.src, self.out, self.tag, self.trim = os.path.join(content, 'set', folder), out, tag, trim
        self.content, self.stuff = content, Stuff(drawings, look)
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
                glow = Image.fromarray((np.clip((a @ [.3, .59, .11])[..., None] * self.stuff.look.glow, 0, 1) * 255).astype(np.uint8))
                q.file = 'own' + self.tag + stem.replace('_', '')[:-1] + '_R.jpg'
                glow.resize((glow.width * 2, glow.height * 2), Image.LANCZOS).save(os.path.join(self.out, q.file[:-4] + '.png'))
                continue
            name = 'own' + self.tag + kind.lower() + ('b' if q.file.lower().endswith('tga') else '')
            old = mufiles.read(found)
            sharp = os.path.join(REDRAWN, os.path.relpath(found, self.content) + '.webp')
            sharp = Image.open(sharp).convert(old.mode) if os.path.exists(sharp) else old
            new_picture = repaint(self.stuff, sharp, self.trim)
            if q.file.lower().endswith('tga'):
                new_picture.putalpha(old.getchannel('A').resize(new_picture.size, Image.LANCZOS))
                q.file = name + '.tga'
            else:
                q.file = name + '.jpg'
            new_picture.save(os.path.join(self.out, name + '.png'))
        m.meshes = [q for q in m.meshes if q.f]
        self.body = m
        shapes = shapes(self) if callable(shapes) else shapes
        for shape, choose, file, size in [(s, c, self.stuff.look.file + '.jpg', SIZE) for s, c in shapes] + [(s, c, self.stuff.look.eyes + '.jpg', (64, 64)) for s, c in eyes]:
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
    for name, look in LOOKS.items():
        if len(sys.argv) < 5 or name in sys.argv[4:]:
            s = Stuff(drawings, look)
            page(s, os.path.join(out, look.file + '.png'))
            eye(s, os.path.join(out, look.eyes + '.png'))
            print(name, getattr(veidi, name)(content, drawings, out, look).count)
