"""lapa.py: the pictures of the dragon items. Each class has a colour of its own: smooth lacquered plates with gold (or silver) rims.

page() makes the one picture that all the new pieces of a class share. Its upper half is the dragon of the drawing MU-Zvinas/59-pukis-2
in the colours of the class (coordinates in px of the drawing), the empty corner under the horns and the lower half hold the patches:
LACQUER (lacquer), FIELD (a banded sleeve), METAL (that of the rims), BONE, PLATE (a large pointed
plate with a rim and an ornament), SPLINT (a long guard for shin and forearm), EDGE (a bright blade, from left to right)."""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
SIZE = (1464, 1472)
LACQUER, FIELD, METAL, BONE = (690, 500, 808, 730), (812, 500, 930, 730), (940, 500, 1150, 730), (1360, 500, 1460, 730)
PLATE, SPLINT, EDGE = (4, 740, 484, 1468), (490, 740, 890, 1468), (896, 740, 1460, 960)


def light(a, gamma=.62):
    """The drawings are made for a dark page."""
    return np.clip(np.asarray(a, float) / 255, 0, 1) ** gamma


def smooth(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def ramp(stops, level):
    """The colour of a material at a lightness 0..1, from dark to shining."""
    level = np.asarray(level, float)
    at = np.linspace(0, 1, len(stops))
    return np.stack([np.interp(level, at, [s[k] for s in stops]) for k in range(3)], -1)


GOLD = [(.20, .09, .01), (.52, .29, .06), (.84, .58, .17), (.98, .82, .40), (1., .97, .80)]
SILVER = [(.13, .16, .23), (.40, .46, .56), (.70, .76, .84), (.91, .95, .99), (1., 1., 1.)]


class Look:
    """The colours of one class: plates, rims, blades, the skin of the wings (from the bone to the edge) and what glows."""
    def __init__(self, file, plate, trim, edge, skin, glow, eye, body):
        self.file, self.plate, self.trim, self.edge, self.skin, self.glow, self.eye = file, plate, trim, edge, skin, np.array(glow), np.array(eye)
        self.body = body                                                        # how light the suit under the plates is, 0..1
        self.eyes, self.embers = file.replace('own', 'ownacs') + '_R', file.replace('own', 'ownkvele') + '_R'      # _R: added light


LOOKS = dict(
    knight=Look('ownpukis', [(.16, .0, .02), (.42, .02, .03), (.72, .07, .06), (.93, .22, .14), (1., .72, .55)], GOLD, SILVER,
                [(.45, .02, .03), (.78, .12, .05), (.98, .42, .08), (1., .74, .25)], (1., .45, .10), (1.25, 1., .5), .37),
    wizard=Look('ownburvjis', [(.02, .03, .16), (.05, .14, .42), (.11, .32, .76), (.30, .58, .96), (.82, .94, 1.)], SILVER, SILVER,
                [(.05, .12, .45), (.12, .38, .85), (.35, .72, 1.), (.80, .96, 1.)], (.25, .60, 1.), (.5, 1., 1.3), .42),
    elf=Look('ownelfas', [(.0, .11, .10), (.02, .28, .23), (.05, .54, .42), (.30, .82, .64), (.86, 1., .92)], GOLD, SILVER,
             [(.04, .46, .40), (.22, .78, .66), (.66, .97, .86), (1., 1., .92)], (.35, 1., .65), (1.2, 1.1, .4), .42))
WHITE = [(.26, .27, .33), (.54, .56, .62), (.80, .82, .87), (.94, .95, .98), (1., 1., 1.)]


def outline(t):
    """Half the width of a large plate (0..1) from its root to its tip."""
    return np.interp(t, [0, .08, .2, .36, .52, .66, .78, .88, .95, 1], [.80, .87, .95, 1, .97, .86, .66, .40, .18, 0])


def guard(t):
    """The same for a splint: long, nearly straight, pointed at the end."""
    return np.interp(t, [0, .06, .3, .6, .76, .88, .96, 1], [.86, 1, .96, .82, .68, .42, .15, 0])


class Stuff:
    """The drawing and the colours of a class."""
    def __init__(self, drawings, look):
        head = Image.open(os.path.join(drawings, '59-pukis-2.png')).convert('RGB')
        self.head, self.look = head.crop((36, 150, 36 + SIZE[0], 150 + 736)), look

    def plate(self, level):
        return ramp(self.look.plate, level)

    def trim(self, level):
        return ramp(self.look.trim, level)

    def edge(self, level):
        return ramp(self.look.edge, level)

    def skin(self, level):
        return ramp(self.look.skin, level)


def blurred(a, r):
    return np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), float) / 255


def dragon_head(stuff):
    """The drawing in the colours of the class: its steel becomes lacquer, its bronze the metal of the rims."""
    a = light(stuff.head, .55)
    high = a.max(2)
    level = blurred(a @ [.3, .59, .11], 1.2)                                     # without the scratches of the stone
    coloured = blurred(smooth((high - a.min(2)) / np.maximum(high, .05), .14, .28) * smooth(high, .08, .2), 2.5)[..., None]
    y, x = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    tips = (smooth(x, 960, 1330) * smooth(y, 300, 262))[..., None]               # the long horns end in the metal of the rims
    steel = stuff.plate(np.clip((level - .06) * 1.30, 0, .90) ** .95) * (1 - tips) + stuff.trim(np.clip(level * 1.25 - .02, 0, .95)) * tips
    c = steel * (1 - coloured) + stuff.trim(np.clip(level * 1.5 - .05, 0, 1)) * coloured
    hollow = np.maximum(smooth(high, .16, .04), (x < 6) | (y > 720))[..., None]    # no black holes where a shape is a little larger than the drawing
    return c * (1 - hollow) + stuff.plate(.22) * hollow


def flames(size, lines):
    """Tapering strokes as a mask: lines of (points 0..1, width px)."""
    w, h = size
    im = Image.new('L', (w * 2, h * 2))
    d = ImageDraw.Draw(im)
    t = np.linspace(0, 1, 500)[:, None]
    for points, wide in lines:
        p = [np.array([q], float) * [w * 2, h * 2] for q in points]
        while len(p) > 1:                                                       # a Bezier curve
            p = [a * (1 - t) + b * t for a, b in zip(p, p[1:])]
        for (x, y), k in zip(p[0], np.sin(np.pi * (.10 + .90 * t[:, 0])) ** .8):
            r = max(wide * k, .8)
            d.ellipse((x - r, y - r, x + r, y + r), fill=255)
    return np.asarray(im.resize((w, h), Image.LANCZOS), float) / 255


def framed(stuff, size, edge, rim, ornament=(), tip=1.25):
    """A lacquered plate of the outline edge(t) with a raised rim, light in its middle and dark beside the rim."""
    w, h = size
    y, x = np.mgrid[0:h, 0:w] + .5
    X, Y = x / w * 2 - 1, y / h
    half = edge(Y)
    side = (half - abs(X)) * w / 2 * .93                                        # px to the edge
    d = np.minimum(np.minimum(side, y * 1.0), (1 - Y) * h / tip)
    inner = d - rim
    level = .50 + .16 * np.exp(-((X + .22) / .34) ** 2) - .13 * smooth(abs(X), .3, 1) + .10 * (1 - Y) - .05 * Y
    level += .30 * np.exp(-((X + .30) / .10) ** 2 - ((Y - .30) / .22) ** 2)      # a long soft highlight
    level += .10 * np.exp(-(X / .018) ** 2) * smooth(Y, .1, .3) - .10 * np.exp(-((X - .035) / .03) ** 2) * smooth(Y, .1, .3)      # the ridge
    level *= 1 - .55 * np.exp(-(np.maximum(inner, 0) / (rim * .75)) ** 2)
    c = stuff.plate(np.clip(level, 0, 1))
    if ornament:
        m = flames(size, ornament)
        shadow = np.roll(blurred(m, 5), (3, 2), (0, 1))
        c = c * (1 - .55 * np.clip(shadow - m, 0, 1))[..., None]
        relief = m - np.roll(blurred(m, 2), (3, 2), (0, 1))
        c = c * (1 - m[..., None]) + stuff.trim(np.clip(.62 + .5 * relief - .12 * Y, 0, 1)) * m[..., None]
    k = np.clip(d / rim, 0, 1)
    turn = .5 + .5 * np.where(X < 0, 1, -1) * np.cos(np.pi * k) * -1
    metal = stuff.trim(np.clip(.34 + .42 * np.sin(np.pi * k) + .22 * turn, 0, 1))
    m = smooth(inner, 1.2, -1.2)[..., None]
    return c * (1 - m) + metal * m


def page(stuff, out):
    a = np.zeros((SIZE[1], SIZE[0], 3))
    a[:736] = dragon_head(stuff)
    a[736:] = stuff.plate(.45)
    yy, xx = np.mgrid[0:SIZE[1], 0:SIZE[0]].astype(float)

    def patch(box, c):
        a[box[1]:box[3], box[0]:box[2]] = c
    part = lambda box: ((xx[box[1]:box[3], box[0]:box[2]] - box[0] + .5) / (box[2] - box[0]), (yy[box[1]:box[3], box[0]:box[2]] - box[1] + .5) / (box[3] - box[1]))
    x, y = part(LACQUER)
    patch(LACQUER, stuff.plate(.50 + .14 * np.cos((x - .4) * np.pi) - .10 * y))
    x, y = part(FIELD)                                                          # lacquer with three thin rims across
    band = np.min([abs(y - k) for k in (.04, .36, .68, .97)], 0) * 230
    c = stuff.plate(np.clip(.58 - .30 * abs(x - .1) - .22 * np.exp(-((band - 8) / 5) ** 2), 0, 1))
    m = smooth(band, 6.5, 4.5)[..., None]
    patch(FIELD, c * (1 - m) + stuff.trim(np.clip(.85 - (band / 6) * .4 - .2 * x, 0, 1)) * m)
    x, y = part(METAL)
    patch(METAL, stuff.trim(.60 + .20 * np.cos((x - .35) * np.pi * 2) - .14 * y))
    x, y = part(BONE)
    patch(BONE, ramp([(.55, .42, .26), (.93, .85, .68), (1., .97, .90)], .35 + .5 * y + .15 * np.cos(x * np.pi)))
    w, h = PLATE[2] - PLATE[0], PLATE[3] - PLATE[1]
    lines = [([(.5, .92), (.5, .66), (.5, .44)], 20)]
    for s in (1, -1):
        f = lambda *p: [(.5 + s * a, b) for a, b in p]
        lines += [(f((0, .84), (.12, .66), (.34, .66), (.29, .36)), 21), (f((.02, .64), (.12, .50), (.24, .48), (.17, .20)), 18)]
    patch(PLATE, framed(stuff, (w, h), outline, 26, lines))
    w, h = SPLINT[2] - SPLINT[0], SPLINT[3] - SPLINT[1]
    lines = [([(.5, .90), (.5, .66), (.5, .50)], 15)]
    for s in (1, -1):
        f = lambda *p: [(.5 + s * a, b) for a, b in p]
        lines += [(f((0, .50), (.14, .36), (.32, .38), (.24, .10)), 18), (f((0, .78), (.10, .64), (.27, .66), (.22, .42)), 17)]
    patch(SPLINT, framed(stuff, (w, h), guard, 24, lines))
    x, y = part(EDGE)                                                           # y 0 and 1: the two cutting edges, .5 the ridge
    side = abs(y - .5) * 2
    c = stuff.edge(np.clip(np.where(y < .5, .74, .56) + .30 * smooth(side, .72, .80) - .26 * np.exp(-((side - .70) / .05) ** 2) + .10 * np.sin(x * 9 + y * 2) * (1 - side), 0, 1))
    patch(EDGE, c)
    im = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8))
    im = im.resize((1024, 1024), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 50, 2))
    im.save(out)
    return im


def eye(stuff, out):
    """The burning eye, for a _R texture: what is black there adds no light."""
    e = light(stuff.head.crop((632, 205, 748, 275)).resize((64, 64), Image.LANCZOS), .8)
    y, x = np.mgrid[-1:1:64j, -1:1:64j]
    e = (e @ [.5, .5, 0])[..., None] * smooth(np.hypot(x, y), 1, .72)[..., None]
    Image.fromarray((np.clip(e * 1.5 * stuff.look.eye, 0, 1) * 255).astype(np.uint8)).save(out)


def ember(stuff, out):
    """A soft glowing strip, for a _R texture: bright along the middle of its height, fading to both ends."""
    y, x = np.mgrid[-1:1:64j, 0:1:64j]
    a = np.exp(-(y / .34) ** 2) * smooth(x, 0, .12) * smooth(x, 1, .6) * smooth(abs(y), 1, .8)
    core = np.exp(-(y / .12) ** 2) * smooth(x, 0, .12) * smooth(x, 1, .7)
    c = a[..., None] * stuff.look.glow * .7 + core[..., None] * (.4 + .6 * stuff.look.glow) * .6
    Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8)).save(out)


if __name__ == '__main__':
    for name, look in LOOKS.items():
        page(Stuff(sys.argv[1], look), '%s/%s.png' % (sys.argv[2], look.file))
