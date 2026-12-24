"""lapa.py: the one picture that all the new dragon pieces share, cut from the drawing MU-Zvinas/59-pukis-2.

Its coordinates (px) are those of the drawing, SIZE wide and high; the empty corner under the
horns holds the patches: STEEL, FIELD (a field of scales), BRONZE, SCALE (one pointed scale), BONE.
"""
import os, sys
import numpy as np
from PIL import Image, ImageFilter
SIZE = (1464, 736)
STEEL, FIELD, BRONZE, SCALE, BONE = (690, 500, 808, 730), (812, 500, 930, 730), (940, 500, 1150, 730), (1160, 500, 1350, 730), (1360, 500, 1460, 730)


def light(a, gamma=.62):
    """The drawings are made for a dark page; on a figure in the game they would be nearly black."""
    return np.clip(np.asarray(a, float) / 255, 0, 1) ** gamma


def smooth(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def tiled(im, size):
    """A piece of a surface whose edges meet."""
    im = im.resize((size, size), Image.LANCZOS)
    a = np.asarray(im, float)
    t = np.abs(np.linspace(-1, 1, size))
    w = smooth(t, .55, 1)
    b = np.roll(a, size // 2, 0)
    a = a * (1 - w[:, None, None]) + b * w[:, None, None]
    b = np.roll(a, size // 2, 1)
    return a * (1 - w[None, :, None]) + b * w[None, :, None]


class Stuff:
    """Steel and bronze of the drawings as tiling pictures, 0..1."""
    def __init__(self, drawings):
        head = Image.open(os.path.join(drawings, '59-pukis-2.png')).convert('RGB')
        self.head = head.crop((36, 150, 36 + SIZE[0], 150 + SIZE[1]))
        panel = Image.open(os.path.join(drawings, '08-panelis.png')).convert('RGB').crop((260, 340, 760, 840))
        self.steel = light(tiled(panel, 256), .7)
        self.steel *= .40 / self.steel.mean()
        bronze = self.head.crop((100, 262, 236, 332))
        self.bronze = light(tiled(bronze, 256), .5)
        self.bronze *= np.array([.56, .43, .28]) / self.bronze.mean((0, 1))

    @staticmethod
    def at(im, u, v):
        """The tiling picture at u, v (1 = once across)."""
        n = im.shape[0]
        x, y = (u % 1) * n, (v % 1) * n
        x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
        fx, fy = (x - x0)[..., None], (y - y0)[..., None]
        g = lambda a, b: im[b % n, a % n]
        return (g(x0, y0) * (1 - fx) + g(x0 + 1, y0) * fx) * (1 - fy) + (g(x0, y0 + 1) * (1 - fx) + g(x0 + 1, y0 + 1) * fx) * fy


def scales(u, v):
    """Rows of pointed scales, tip towards +v, 1 wide and .7 apart -> (height 0..1, how near the rim 0..1, number)."""
    best = np.full(u.shape, -9.)
    rim = np.zeros(u.shape)
    number = np.zeros(u.shape)
    row0 = np.floor(v / .7)
    for k in range(-2, 2):                      # a lower row lies under the one above it
        row = row0 + k
        x = u + .5 * (row % 2)
        cell = np.floor(x)
        x = (x - cell - .5) * 2                 # -1..1 across
        y = (v - row * .7) / 1.25               # 0 at the root, 1 at the tip
        side = np.where(y < .45, 1.02, 1.02 * (1 - ((y - .45) / .55).clip(0, 1) ** 1.25))
        d = np.minimum(side - abs(x), (1 - y) * 1.3)
        inside = (d > 0) & (y > -.2)
        h = 1 + .35 * y - .22 * abs(x) - row * 1e-3
        h = np.where(inside, h + (k < 0) * .0 - k * 1., -9)
        take = h > best
        best = np.where(take, h, best)
        rim = np.where(take, d, rim)
        number = np.where(take, cell * 57 + row * 131, number)
        depth = np.where(take, y, 0) if k == -2 else np.where(take, y, depth)
        across = np.where(take, x, 0) if k == -2 else np.where(take, x, across)
    return depth.clip(0, 1), rim, number, across


def scaled(stuff, u, v, wear=1.):
    """Color of a field of steel scales."""
    y, rim, number, x = scales(u, v)
    tone = .80 + .30 * np.abs(np.sin(number * 12.9898)) 
    base = stuff.at(stuff.steel, u * .37 + number * .173, v * .37 + number * .37)
    shade = (.42 + .75 * y) * (1 - .22 * abs(x)) * np.where(x < 0, 1.08, .9) * tone
    ridge = np.exp(-(x / .10) ** 2) * .16
    edge = np.exp(-(rim / .10) ** 2) * (.25 + .75 * y) * wear
    c = base * (shade + ridge)[..., None]
    return c * (1 - .55 * edge[..., None]) + np.array([.86, .84, .80]) * (.55 * edge * (.6 + base.mean(-1)))[..., None]


def page(stuff, out):
    a = light(stuff.head)
    yy, xx = np.mgrid[0:SIZE[1], 0:SIZE[0]].astype(float)
    grain = stuff.at(stuff.steel, xx / 260, yy / 260)
    dark = np.maximum(smooth(a.max(2), .10, .02), (xx < 6) | (yy > 720))[..., None]        # no black holes where a shape is a little larger than the drawing
    a = a * (1 - dark) + grain * .30 * dark

    def patch(box, c):
        a[box[1]:box[3], box[0]:box[2]] = c
    part = lambda box: (xx[box[1]:box[3], box[0]:box[2]] - box[0], yy[box[1]:box[3], box[0]:box[2]] - box[1])
    x, y = part(STEEL)
    patch(STEEL, stuff.at(stuff.steel, x / 230, y / 230) * 1.15)
    x, y = part(FIELD)
    patch(FIELD, scaled(stuff, x / 118 * 3, y / 230 * 5.6) * 1.05)
    x, y = part(BRONZE)
    patch(BRONZE, stuff.at(stuff.bronze, x / 210, y / 210))
    x, y = part(SCALE)                                  # root at the top, tip at the bottom, ridge in the middle
    X, Y = x / 95 - 1, y / 230
    side = np.where(Y < .45, 1, 1 - ((Y - .45) / .55).clip(0, 1) ** 1.2)
    rim = np.minimum((side - abs(X)) * 95, (1 - Y) * 160)
    c = stuff.at(stuff.steel, x / 230 + .3, y / 230 + .1) * (.26 + 1.0 * Y ** .8)[..., None] * np.where(X < 0, 1.14, .80)[..., None]
    e = ((np.exp(-(rim / 7) ** 2) * .85 + np.exp(-(X * 95 / 5) ** 2) * .30) * (.25 + .75 * Y))[..., None]
    patch(SCALE, c * (1 - e) + np.array([.90, .86, .78]) * e)
    x, y = part(BONE)
    patch(BONE, np.array([.80, .72, .56]) * (.55 + .5 * y / 230)[..., None] * (.8 + .5 * stuff.at(stuff.steel, x / 200, y / 200)))
    im = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8))
    im = im.resize((1024, 512), Image.LANCZOS).filter(ImageFilter.UnsharpMask(1, 60, 2))
    im.save(out)
    return im


def eye(stuff, out):
    """The burning eye, for a _R texture: what is black there adds no light."""
    e = light(stuff.head.crop((632, 205, 748, 275)).resize((64, 64), Image.LANCZOS), .8)
    y, x = np.mgrid[-1:1:64j, -1:1:64j]
    e = e * smooth(np.hypot(x, y), 1, .72)[..., None]
    Image.fromarray((np.clip(e * [1.25, 1, .7], 0, 1) * 255).astype(np.uint8)).save(out)


def ember(out):
    """A soft glowing strip, for a _R texture: bright along the middle of its height, fading to both ends."""
    y, x = np.mgrid[-1:1:64j, 0:1:64j]
    a = np.exp(-(y / .34) ** 2) * smooth(x, 0, .12) * smooth(x, 1, .6) * smooth(abs(y), 1, .8)
    core = np.exp(-(y / .12) ** 2) * smooth(x, 0, .12) * smooth(x, 1, .7)
    c = a[..., None] * np.array([1., .36, .05]) * .8 + core[..., None] * np.array([1., .75, .35]) * .7
    Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8)).save(out)


if __name__ == '__main__':
    s = Stuff(sys.argv[1])
    page(s, sys.argv[2] + '/ownpukis.png')
    eye(s, sys.argv[2] + '/ownacs_R.png')
    v, u = np.mgrid[0:6:384j, 0:6:384j]
    Image.fromarray((np.clip(scaled(s, u, v), 0, 1) * 255).astype(np.uint8)).save(sys.argv[2] + '/scales.png')
