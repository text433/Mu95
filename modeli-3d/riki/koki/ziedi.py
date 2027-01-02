"""ziedi.py <Content> <out Content>: the flowers and small leaves of Noria, drawn petal by petal.

flower.ozt (nine flowers) and flower03.ozt (a bud's petal, a heart leaf, a frond) were 64 x 64 points for all of them, about twenty points a
flower.  They are drawn anew at 512 x 512, every flower in its old place and size, its colours taken ring by ring from the old one.  The
models and the names of the pictures stay as they were.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import mufiles
from ozols import find, same_mean, spread
from paparde import frond
PLACE = os.path.join('map', '03-Noria', 'objects')
SIZE, OVER = 512, 2
rg = np.random.default_rng(7)


class Sheet:
    def __init__(self, old):
        self.old = old; self.n = SIZE * OVER; self.a = np.zeros((self.n, self.n, 4)); self.tag = np.zeros((self.n, self.n), int); self.now = 0; self.y, self.x = (np.mgrid[:self.n, :self.n] + .5) / self.n

    def rings(self, c, r, n=9):
        """The old colours from the middle of a flower to its rim."""
        o = self.old; h, w = o.shape[:2]; y, x = (np.mgrid[:h, :w] + .5) / (h, w)[0]; d = np.hypot(x - c[0], y - c[1]) / r; on = o[..., 3] > 150; got = []
        for k in range(n):
            s = on & (np.abs(d - k / (n - 1)) < .09 + .03 * (k == 0)); got.append(o[s][:, :3].mean(0) if s.sum() else got[-1])
        return np.array(got)

    def petal(self, foot, turn, long, wide, shape, color, edge=.75, bend=0.):
        """One petal: shape(u) its half width 0..1, color(u, v) its colour; u runs from the foot to the tip, v -1..1 across."""
        pad = long * 1.1 + wide; lo = [max(int((c - pad) * self.n), 0) for c in foot]; hi = [min(int((c + pad) * self.n) + 1, self.n) for c in foot]; box = np.s_[lo[1]:hi[1], lo[0]:hi[0]]
        x, y = self.x[box] - foot[0], self.y[box] - foot[1]; c, s = np.cos(turn), np.sin(turn); u = (x * c + y * s) / long; w = (-x * s + y * c) - bend * long * u * u; h = shape(np.clip(u, 0, 1)) * wide + 1e-6; v = w / h
        on = np.clip((1 - np.abs(v)) * h * self.n + .5, 0, 1) * (u > 0) * (u < 1)
        rgb = color(np.clip(u, 0, 1), np.clip(v, -1, 1)) * (1 - (1 - edge) * np.abs(np.clip(v, -1, 1))[..., None] ** 5); p = self.a[box]
        p[..., :3] = p[..., :3] * (1 - on[..., None]) + rgb * on[..., None]; p[..., 3] = np.maximum(p[..., 3], on * 255); self.tag[box][on > .01] = self.now

    def disc(self, c, r, color, grain=.25):
        """The middle of a flower: small knobs in the spiral of a sunflower."""
        n = int(60 if r > .02 else 26)
        for k in range(n, 0, -1):
            a = k * 2.39996; d = r * np.sqrt(k / n); own = 1 + rg.uniform(-grain, grain); q = r * 1.5 / np.sqrt(n); tone = color * own
            at = c[0] + np.cos(a) * d, c[1] + np.sin(a) * d; box = tuple(np.s_[max(int((g - q) * self.n) - 1, 0):int((g + q) * self.n) + 2] for g in at[::-1]); x, y, p = self.x[box] - at[0], self.y[box] - at[1], self.a[box]
            lo = np.hypot(x, y); on = np.clip((q - lo) * self.n + .5, 0, 1); lit = np.clip(1.12 - .5 * (lo / q) ** 2 - .25 * (x + y) / q, .4, 1.4)
            p[..., :3] = p[..., :3] * (1 - on[..., None]) + (tone * lit[..., None]) * on[..., None]; p[..., 3] = np.maximum(p[..., 3], on * 255); self.tag[box][on > .01] = self.now

    def done(self):
        a = np.clip(self.a, 0, 255); small = a.reshape(SIZE, OVER, SIZE, OVER, 4); al = small[..., 3:4]; rgb = (small[..., :3] * al).sum((1, 3)) / np.maximum(al.sum((1, 3)), 1); return np.concatenate([rgb, al.mean((1, 3))], -1)


def along(rings, own, a=0., b=1., veins=5, deep=.10):
    """Colour along a petal from the rings of the old flower, with fine lines lengthwise."""
    n = len(rings) - 1; ph = rg.uniform(0, 6)
    def color(u, v):
        t = np.clip((a + (b - a) * u) * n, 0, n - 1e-3); i = t.astype(int); f = (t - i)[..., None]; c = rings[i] * (1 - f) + rings[i + 1] * f
        return c * (own * (1 + deep * np.cos(v * veins * np.pi + ph * 0) - .10 * np.abs(v) + .06 * (v < 0)))[..., None]
    return color


blunt = lambda u: np.clip(u / .55, 0, 1) ** .7 * np.clip((1 - u) / .25, 0, 1) ** .5
round_ = lambda u: np.sin(np.pi * np.clip(u, 0, 1) ** .72) ** .62
ribbon = lambda u: (.45 + .55 * np.clip(u / .5, 0, 1)) * np.clip((1 - u) / .14, 0, 1) ** .5
cup = lambda u: np.clip(.12 + u * 1.15, 0, 1) * np.clip((1 - u) / .22, 0, 1) ** .45
point = lambda u: np.clip(u / .4, 0, 1) ** .8 * np.clip((1 - u) / .6, 0, 1) ** .7


def star(s, c, r, n, wide, shape, layers=1, inner=.10, own=.12, squash=1., turn=0., shade=.72):
    """Petals in rings, the outer ones below."""
    rings = s.rings(c, r)
    for k in range(layers):
        g = 1 - .30 * k
        for i in rg.permutation(n):
            t = turn + (i + .5 * k) * 2 * np.pi / n + rg.normal(0, .25 / n); l = r * g * rg.uniform(.93, 1.03); foot = (c[0] + np.cos(t) * r * inner, c[1] + np.sin(t) * r * inner)
            s.petal(foot, t, l - r * inner, wide * r, shape, along(rings, rg.uniform(1 - own, 1 + own), inner, g), shade, rg.normal(0, .05))


def pompon(s, c, r, n, squash=1., wide=.17):
    """A full flower: short petals from the rim to the middle, every ring over the one before."""
    rings = s.rings(c, r)
    for k in range(7):
        g = 1 - k / 7.6; m = max(int(n * g), 5)
        for i in rg.permutation(m):
            t = (i + .5 * (k % 2)) * 2 * np.pi / m + rg.normal(0, .12 / m); l = r * .34; d = max(r * g - l, 0); foot = (c[0] + np.cos(t) * d, c[1] + np.sin(t) * d * squash)
            s.petal(foot, t, l * rg.uniform(.92, 1.08), wide * r * (.75 + .35 * g), round_, lambda u, v, o=rg.uniform(.86, 1.12), e=along(rings, 1., max(g - .3, 0), g, 3, .06): e(u, v) * (o * (.62 + .55 * u))[..., None], .68)


def flowers(old):
    s = Sheet(old)
    s.now = 0; pompon(s, (.180, .165), .150, 15, .85)
    s.now = 1; c = (.530, .145); rings = s.rings(c, .13)
    for x, y in ((.462, .025), (.685, .070), (.598, .275), (.395, .245)):
        t = np.arctan2(y - c[1], x - c[0]); s.petal(c, t, np.hypot(x - c[0], y - c[1]), .047, lambda u: np.clip(.25 + u * 1.3, 0, 1) * np.clip((1 - u) / .35, 0, 1) ** .5, along(rings, rg.uniform(.95, 1.06), .1, 1.), .80, .04)
    s.disc(c, .012, rings[0])
    s.now = 2; c = (.835, .285); rings = s.rings((.83, .16), .14)                                       # the tulip, from its foot
    for t, l, w, o in ((-1.80, .262, .058, .80), (-1.32, .262, .058, .78), (-1.98, .25, .060, .97), (-1.14, .245, .056, .93), (-1.57, .258, .070, 1.05)): s.petal(c, t, l, w, lambda u: np.sin(np.pi * np.clip(u, 0, 1) ** .62) ** .6, along(rings, o, .9, .1, 7, .05), .66)
    s.now = 3; c = (.165, .490); rings = s.rings(c, .15)
    for x, y in ((.072, .350), (.290, .368), (.268, .630), (.022, .612)):
        t = np.arctan2(y - c[1], x - c[0]); s.petal(c, t, np.hypot(x - c[0], y - c[1]), .082, lambda u: np.clip(.2 + u * 1.5, 0, 1) * np.clip((1 - u) / .42, 0, 1) ** .5, along(rings, rg.uniform(.95, 1.05), 0, 1., 9, .05), .78)
    for k in range(34):
        t = k * 2.39996; d = .055 * np.sqrt(k / 34) + .008; s.petal((c[0] + np.cos(t) * d * .35, c[1] + np.sin(t) * d * .35), t, d * .75, .0028, lambda u: np.where(u > .75, 1.6, .7), lambda u, v: np.where(u[..., None] > .72, rings[3] * 1.05, rings[1] * .85), 1.)
    s.disc(c, .014, rings[0])
    s.now = 4; pompon(s, (.525, .500), .165, 22, 1., .125)
    s.now = 5; star(s, (.845, .490), .150, 7, .40, cup, 2, .04, .09, shade=.62); s.disc((.845, .490), .024, s.rings((.845, .490), .15)[0] * .92)
    s.now = 6; star(s, (.165, .840), .152, 21, .115, ribbon, 2, .25, .07, shade=.62); s.disc((.165, .840), .050, s.rings((.165, .840), .15)[1])
    s.now = 7; c = (.515, .820); o = old[43:, 21:43]; o = o[o[..., 3] > 200][:, :3]; red = o[o[:, 1] < 100].mean(0); pale = o[(o[:, 1] > 150) & (o[:, 2] > 190)].mean(0)
    for i in rg.permutation(9):                              # pale petals with red tips
        t = i * 2 * np.pi / 9 + rg.normal(0, .05); own = rg.uniform(.9, 1.08); edge = rg.uniform(.60, .70)
        s.petal((c[0] + np.cos(t) * .02, c[1] + np.sin(t) * .02), t, .122 * rg.uniform(.94, 1.06), .036, blunt, lambda u, v, own=own, edge=edge: (pale + (red - pale) * np.clip((u - edge + .05 * np.cos(v * 9)) / .16, 0, 1)[..., None]) * (own * (.80 + .22 * np.clip(u * 2, 0, 1) + .06 * np.cos(v * 12)))[..., None], .68)
    s.disc(c, .036, s.rings(c, .13)[1])
    s.now = 8; star(s, (.830, .848), .148, 25, .105, ribbon, 2, .18, .10, shade=.60); s.disc((.830, .848), .028, s.rings((.830, .855), .16)[0] * 1.1)
    cell = lambda k: old[k // 3 * 64 // 3:(k // 3 + 1) * 64 // 3, k % 3 * 64 // 3:(k % 3 + 1) * 64 // 3]
    for k in range(9):                                       # every flower keeps its mean colour
        m = (s.tag == k) & (s.a[..., 3] > 0); o = cell(k); s.a[m, :3] = same_mean(s.a[m, :3][None], s.a[m, 3][None], o[o[..., 3] > 150][:, :3].mean(0))[0]
    a = s.done()
    a[..., :3] = np.clip(a[..., :3], 0, 255); return spread(a)


def leaves(old):
    s = Sheet(old); n = SIZE; part = lambda x0, x1, y0, y1: old[int(y0 * 64):int(y1 * 64), int(x0 * 64):int(x1 * 64)]
    o = part(0, .46, 0, 1).copy(); o[(np.arange(64)[:, None] > 45) & (np.arange(o.shape[1]) > 24), 3] = 0         # the bud's petal: the old tones across and along it, with lengthwise veins
    half = np.array([(r[:, 3] > 128).sum() / 128 for r in o]); mid = np.array([np.where(r[:, 3] > 128)[0].mean() / 64 if (r[:, 3] > 128).any() else .2 for r in o]); ys = (np.arange(64) + .5) / 64; ker = np.hanning(17)[1:-1]; ker /= ker.sum(); sm = lambda q: np.convolve(np.pad(q, 7, 'reflect', reflect_type='odd'), ker, 'valid')
    h = np.interp(s.y, ys, sm(half)); m = np.interp(s.y, ys, sm(mid)); v = (s.x - m) / np.maximum(h, 1e-3); on = np.clip((1 - np.abs(v)) * h * s.n + .5, 0, 1) * (s.x < .47)
    oy, ox = np.where(o[..., 3] > 200); ov = (( ox + .5) / 64 - np.interp((oy + .5) / 64, ys, sm(mid))) / np.interp((oy + .5) / 64, ys, sm(half)); tone = o[oy, ox, :3]; gs = np.linspace(-1, 1, 15)
    across = np.array([np.average(tone, 0, np.exp(-((ov - g) / .12) ** 2) + 1e-9) for g in gs]); down = np.array([np.average(tone, 0, np.exp(-((oy / 64 - g) / .04) ** 2) + 1e-9) for g in ys]) / tone.mean(0)
    c = np.stack([np.interp(v, gs, across[:, k]) * np.interp(s.y, ys, down[:, k]) for k in range(3)], -1); lines = .5 + .5 * np.cos(v * 15 * np.pi + .6 * np.sin(s.y * 9)); ribs = .5 + .5 * np.cos(v * 47 * np.pi + np.sin(s.y * 14))
    c = c * (.80 + .26 * lines + .12 * ribs - .22 * np.exp(-(v / .045) ** 2) - .25 * np.abs(v) ** 6)[..., None]; w = on > 0; s.a[w, :3] = c[w]; s.a[w, 3] = on[w] * 255
    o = part(.38, .62, .70, 1); mean = o[o[..., 3] > 150][:, :3].mean(0)                     # the heart leaf: two lobes, a midrib and side veins
    cx, top, foot = .488, .727, .955; t = (s.y - top) / (foot - top); x = (s.x - cx) / .105; lobe = np.where(t < .72, np.clip(t / .72, 0, 1) ** .78, np.sqrt(np.clip(1 - ((t - .72) / .36) ** 2, 0, 1))); notch = .30 * np.clip((t - .80) / .20, 0, 1) ** 1.4
    saw = 1 - .05 * (np.abs(((t - .35 * np.abs(x)) * 13) % 1 - .5) * 2); e = np.minimum(lobe * saw - np.abs(x), np.abs(x) - notch); on = np.clip(e * .105 * s.n + .5, 0, 1) * (t > 0) * (t < 1.08) * (s.x > .36) * (s.x < .62)
    q = (t + .55 * np.abs(x)) * 7; vein = np.exp(-(((q % 1) - .5) / .09) ** 2) * (t < .97); rib = np.exp(-(x / .035) ** 2); net = .5 + .5 * np.cos(q * 6.283 + np.abs(x) * 30)
    c = mean * 1.14 * (.86 + .20 * (1 - t) + .16 * (x < 0) - .16 * (x > 0) * (1 - np.abs(x)) + .30 * vein + .5 * rib + .07 * net - .18 * np.clip(.1 - e, 0, .1) * 10)[..., None]; w = on > 0; s.a[w, :3] = c[w]; s.a[w, 3] = on[w] * 255
    o = part(.47, 1, 0, .99); f = o[o[..., 3] > 150][:, :3]; s.petal((.735, .075), -np.pi / 2, .055, .008, point, lambda u, v: f.mean(0) * (1.15 + .2 * u - .2 * np.abs(v))[..., None])
    a = s.done(); o = part(.47, 1, 0, .99); f = o[o[..., 3] > 150][:, :3]; order = f[np.argsort(f @ (.299, .587, .114))]; k = len(f) // 4                                    # the frond of paparde.py
    im = Image.fromarray(np.clip(frond(f.mean(0), order[:k].mean(0), order[-k:].mean(0) * 1.15), 0, 255).astype(np.uint8), 'RGBA'); box = im.getbbox(); im = im.crop(box).resize((int(.245 * 2 * n * .97), int(.94 * n)), Image.LANCZOS); g = np.asarray(im, float).copy()
    g[..., :3] *= (.5 + .5 * np.clip(np.linspace(1, 0, len(g)) / .3, 0, 1))[:, None, None]; g[..., :3] = same_mean(g[..., :3], g[..., 3], f.mean(0)); g[..., 3] = np.clip(g[..., 3] * 1.2, 0, 255); y0, x0 = int(.045 * n), int(.735 * n) - g.shape[1] // 2; cut = min(g.shape[1], n - x0)
    b = a[y0:y0 + len(g), x0:x0 + cut]; g = g[:, :cut]; al = g[..., 3:] / 255; keep = b[..., 3] > g[..., 3]; b[..., :3] = np.where(keep[..., None], b[..., :3], g[..., :3]); b[..., 3] = np.maximum(b[..., 3], g[..., 3])
    a[..., :3] = np.clip(a[..., :3], 0, 255); return spread(a)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name, draw in (('flower.OZT', flowers), ('flower03.OZT', leaves)):
        path = find(os.path.join(content, PLACE), name); old = np.asarray(mufiles.read(path).convert('RGBA'), float); mufiles.write(Image.fromarray(draw(old).round().astype(np.uint8), 'RGBA'), os.path.join(folder, os.path.basename(path))); print(os.path.basename(path), 'ok')
