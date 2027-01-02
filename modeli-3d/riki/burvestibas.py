#!/usr/bin/env python3
"""burvestibas.py <original Content> <modeli-3d/teksturas> [fire01 ...]: fire, smoke and lightning drawn anew, 512 dots and more.

The old pictures are 64 dots wide: a flame was a soft spot.  Here the light of the old picture is carried along by a whirling flow, as gas is, so that it
draws out into tongues and threads; each brightness gets the color which it has in the old picture, and the mean light of every frame stays as it was.
Lightning is a bolt that is broken in two again and again, along the old one.
"""
import os, sys        # needs scipy
import numpy as np
from PIL import Image
from scipy import ndimage as nd
here = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [here, os.path.join(here, 'viss')]
import mufiles


def field(n, rng, lo, hi, slope, h=None):
    """Random waves between lo and hi to a picture, weaker by `slope` for the short ones; mean 0, spread 1."""
    h = h or n; ky, kx = np.meshgrid(np.fft.fftfreq(h) * h, np.fft.fftfreq(n) * n, indexing='ij'); k = np.hypot(kx, ky * n / h); k[0, 0] = 1
    a = np.where((k >= lo) & (k <= hi), k ** -slope, 0) * np.exp(-(k / hi) ** 4); f = np.fft.ifft2(a * np.fft.fft2(rng.standard_normal((h, n)))).real; return f / f.std()


def flow(n, seed, far=.10, lo=2, hi=24, steps=14, rise=0., h=None):
    """Where the gas at every dot came from: the way back through a whirl without sources.  far: how far it went, in pictures; rise: upwards."""
    h = h or n; rng = np.random.default_rng(seed); Y, X = np.mgrid[0:h, 0:n].astype(float); y, x = Y.copy(), X.copy(); P = [field(n, rng, lo, hi, 2.6, h) for _ in range(3)]
    for s in range(steps):
        t = s / max(1, steps - 1) * 2; i = min(1, int(t)); p = P[i] * (1 - (t - i)) + P[i + 1] * (t - i); vy, vx = np.gradient(p); u, v = vy, -vx; q = np.sqrt((u * u + v * v).mean()); u, v = u / q, v / q
        c = [y, x]; x = x - nd.map_coordinates(u, c, order=1, mode='wrap') * far * n / steps; y = y - nd.map_coordinates(v, c, order=1, mode='wrap') * far * n / steps + rise * n / steps
    return y, x


def up(a, n, h=None, soft=.6):
    """A small picture made larger without steps."""
    h = h or n; z = (h / a.shape[0], n / a.shape[1]); return np.clip(nd.gaussian_filter(nd.zoom(a, z, order=3, mode='nearest', grid_mode=True), soft * z[0]), 0, None)


def light(c): return .5 * c.max(-1) + .5 * c.mean(-1)


def palette(c):
    """Brightness -> color, as in the old picture."""
    p = c.reshape(-1, 3); l = light(p); o = np.argsort(l); l, p = l[o], p[o]; e = np.linspace(0, l[-1], 40); w = np.exp(-((e[:, None] - l) / (l[-1] / 26 + 1e-9)) ** 2) + 1e-12; t = (w @ p) / w.sum(1, keepdims=True); t[0] = 0
    e = np.r_[e, e[-1] * 1.7 + 1e-6]; t = np.vstack([t, np.minimum(1, t[-1] * 1.35 + .12 * t[-1].max())]); return lambda x: np.stack([np.interp(x, e, t[:, i]) for i in range(3)], -1)


def same(new, old):
    """The mean light of the old picture."""
    for _ in range(6): new = np.clip(new * (old.mean() / max(new.mean(), 1e-6)), 0, 1)
    return new


def gas(c, n, seed, far=.10, threads=.9, lo=2, hi=9, grain=(4, 90), rise=0., hold=.35, pal=None, sharp=1.15, core=.75, cut=.10, around=False):
    """A picture of fire or smoke, c (small, 0..1), at n dots.  threads: contrast of the threads, hold: how much of the old soft light stays under them,
    core: how smooth the bright middle stays, cut: how sharply the thin gas at the rim ends, around: no seam between right and left."""
    h = n * c.shape[0] // c.shape[1]; W = (lambda a: np.concatenate([a] * 3, 1)) if around else (lambda a: a); z = n if around else 0; large = lambda a: up(np.pad(a, ((0, 0), (4, 4)), 'wrap'), n + 8 * n // c.shape[1], h)[:, 4 * n // c.shape[1]:][:, :n] if around else up(a, n, h); L = large(light(c)); top = L.max(); rng = np.random.default_rng(seed + 99); y, x = flow(n, seed, far, lo, hi, rise=rise, h=h)
    G = field(n, rng, *grain, 1.9, h); w = nd.map_coordinates(W(L), [y, x + z], order=1, mode='constant'); g = nd.map_coordinates(G, [y, x], order=3, mode='wrap'); r = 1 - np.sqrt(g * g + .02) / .95; r = np.clip(r, -1.2, 1)
    d = hold * L + (1 - hold) * w; k = 1 - core * np.clip(d / top, 0, 1); t = d * np.exp(threads * k * r) - cut * top * (1 - r) * k * .5
    edge = np.minimum(1, L / (.05 * top)); t = np.clip(t, 0, None) ** sharp * top ** (1 - sharp) * edge
    own = np.stack([nd.map_coordinates(W(large(c[..., i])), [y, x + z], order=1, mode='constant') for i in range(3)], -1); own = own / (light(own)[..., None] + .02 * top) * t[..., None]       # the yellow and the red places stay where they were
    return same(.5 * (pal or palette(c))(t) + .5 * np.clip(own, 0, 1.2), c)


def frames(c, k, n, seed, **how):
    """A strip of k frames side by side."""
    w = c.shape[1] // k; pal = palette(c); return np.concatenate([gas(c[:, i * w:(i + 1) * w], n, seed + i, pal=pal, **how) for i in range(k)], 1)


def fire01(c): return frames(c, 4, 256, 3, far=.10, threads=1.0, hold=.25, hi=7, core=.4)
def fire02(c): return gas(c, 512, 11, far=.13)
def fire04(c): return gas(c, 512, 12, far=.13)
def flame01(c): return gas(c, 512, 15, far=.13, core=.55)
def smoke01(c): return gas(c, 512, 21, far=.14, threads=.7, cut=.05, core=.5)


def bolt(a, b, rng, rough=.16, least=3.):
    """A line from a to b (y, x) that is broken in two again and again."""
    p = [np.array(a, float), np.array(b, float)]
    while np.hypot(*(p[1] - p[0])) > least:
        q = [p[0]]
        for u, v in zip(p[:-1], p[1:]): d = v - u; q += [(u + v) / 2 + np.array([-d[1], d[0]]) * np.clip(rng.normal(0, rough), -.3, .3), v]
        p = q
    return np.array(p)


def trace(shape, lines, scale=1):
    """Light on the lines [(points, width, light)], drawn twice as large and made smaller."""
    from PIL import ImageDraw
    out = np.zeros(shape)
    for p, w, l in lines:
        im = Image.new('L', (shape[1] * 2, shape[0] * 2)); ImageDraw.Draw(im).line([(x * 2, y * 2) for y, x in p], fill=255, width=max(1, int(round(w * 2))), joint='curve'); out = np.maximum(out, np.asarray(im.resize((shape[1], shape[0]), Image.LANCZOS), float) / 255 * l)
    return out


def strand(L, turn=2):
    """The brightest way from the top row to the bottom row; the column of every row."""
    h, w = L.shape; g = np.log(L + .01); S = g.copy(); back = np.zeros((h, w), int); pad = lambda a: np.pad(a, turn, constant_values=-1e9)
    for y in range(1, h):
        q = pad(S[y - 1]); c = np.stack([q[turn + d:turn + d + w] - .15 * abs(d) for d in range(-turn, turn + 1)]); b = c.argmax(0); back[y] = np.arange(w) + b - turn; S[y] += c.max(0)
    x = [int(S[-1].argmax())]
    for y in range(h - 1, 0, -1): x.append(int(back[y][x[-1]]))
    return np.array(x[::-1])


def lightning_of(c, k, seed, n=3, width=1., twigs=9, rough=.13, wrap=False, glow=1.):
    """Bolts from the top of c to its bottom, k times as large: the n brightest ways of the old picture, broken finer, with twigs, in the old glow."""
    rng = np.random.default_rng(seed); L = light(c); h, w = L.shape; M = L.copy(); lines = []; near = np.arange(w)
    for i in range(n):
        x = strand(M); l = nd.gaussian_filter1d(L[np.arange(h), x] * (1 if i == 0 else (M[np.arange(h), x] > .25 * L.max())), 1.2); keep = np.linspace(0, h - 1, max(4, h // 7)).astype(int); xs = nd.gaussian_filter1d(x.astype(float), .8)
        for a, b in zip(keep[:-1], keep[1:]):
            lev = l[a:b + 1].mean() / L.max()
            if lev < .12: continue
            lines.append((bolt(((a + .5) * k, (xs[a] + .5) * k), ((b + .5) * k, (xs[b] + .5) * k), rng, rough, 2.5), width * k * (.95 if i == 0 else .45) * (.45 + .55 * lev), .35 + .65 * lev))
        for y in range(h): M[y] *= 1 - .97 * np.exp(-((near - x[y]) / 2.2) ** 2)
        if i == 0:
            for _ in range(twigs):
                y = rng.integers(2, h - 8); d = rng.choice([-1, 1]); q = np.array([y * k, xs[y] * k]); r = rng.uniform(.05, .12) * min(h, 4 * w) * k; e = q + [r, d * r * rng.uniform(.4, .9)]; lines.append((bolt(q, e, rng, .2, 2.5), width * k * .22, .5 * l[y] / L.max() + .1)); m = (q + e) / 2; lines.append((bolt(m, m + [r * .5, -d * r * .25], rng, .2, 2.5), width * k * .16, .3 * l[y] / L.max() + .05))
    T = trace((h * k, w * k), lines); pal = palette(c); q = nd.gaussian_filter(np.minimum(c, c / (light(c)[..., None] + 1e-6) * .5 * L.max()), (1.8, 1.8, 0)); soft = np.stack([up(q[..., i], w * k, h * k) for i in range(3)], -1)
    side = np.clip(np.minimum(np.arange(w * k), np.arange(w * k)[::-1]) / (1.5 * k), 0, 1); row = up(np.repeat(np.minimum(1, nd.maximum_filter1d(L.max(1), 3) / (.2 * L.max()))[:, None], 4, 1), 4, h * k)[:, :1]; T = T * side * np.clip(row, 0, 1)
    core = trace((h * k, w * k), [(p, wd * .42, l) for p, wd, l in lines]) * side * np.clip(row, 0, 1); tint = np.stack([up(nd.gaussian_filter(c[..., i], 1.4), w * k, h * k) for i in range(3)], -1); tint = tint / (tint.max(-1, keepdims=True) + 1e-3)     # white inside, around it the color that the old bolt has there
    halo = np.clip(T + .6 * nd.gaussian_filter(T, k * .9) + .5 * nd.gaussian_filter(T, k * .35), 0, 1)[..., None]; top = c.max(); return np.clip(np.maximum(halo * tint * top, pal(core * L.max() * 1.25)) + soft * glow * (1 - .6 * T[..., None]), 0, 1)


def lightning(c):
    """Four bolts, each with a ball of light at its foot."""
    k = 4; w = 64; out = np.zeros((1024, 1024, 3)); foot = 196
    for i in range(4):
        q = c[:, i * w:(i + 1) * w]; r = lightning_of(q, k, 60 + i, n=3, width=1.5, glow=.7); b = gas(q[foot - 20:], w * k, 70 + i, far=.05, threads=.7, hold=.5, hi=10, core=.9, pal=palette(q)); m = np.clip((np.arange(1024) - foot * k) / 50, 0, 1)[:, None, None]; f = np.zeros_like(r); f[(foot - 20) * k:] = b; out[:, i * w * k:(i + 1) * w * k] = r * (1 - m) + np.maximum(f, r * .6 * np.clip((228 * k - np.arange(1024)) / 60, 0, 1)[:, None, None]) * m
    return same(out, c)


def jointthunder01(c):
    """A bolt that lies; its left end meets its right end."""
    q = np.concatenate([c] * 3, 1).transpose(1, 0, 2)[192:576]; r = lightning_of(q, 4, 81, n=3, width=1.7, twigs=14, glow=.7)[256:1280]; f = np.linspace(0, 1, 96)[:, None, None]; r[-96:] = r[-96:] * (1 - f ** 8) + r[:1] * f ** 8 ; return same(r.transpose(1, 0, 2), c)


def poundingball(c): return gas(c, 512, 92, far=.08, threads=1.2, hi=12, core=.75, grain=(6, 120))
def motion_blur_r(c): return gas(c, 256, 93, far=.05, threads=.7, hi=6, core=.9, grain=(3, 60))
def motion_blur_r2(c): return gas(c, 512, 94, far=.05, threads=.7, hi=6, core=.9, grain=(3, 60))
def dots(c, sharp, near=5):
    """The bright dots of the old picture as round sparks: [(y, x, color, size)], and the picture without them."""
    L = light(c); base = nd.median_filter(c, (5, 5, 1)); D = L - light(base); top = (D == nd.maximum_filter(D, near)) & (D > sharp); return [(y, x, c[y, x], D[y, x]) for y, x in zip(*np.nonzero(top))], np.minimum(base, c)


def sparks(shape, pts, k, size):
    out = np.zeros(shape); R = int(k * size * 4)
    for y, x, col, d in pts:
        cy, cx = (y + .5) * k, (x + .5) * k; y0, x0 = max(0, int(cy - R)), max(0, int(cx - R)); Y, X = np.mgrid[y0:min(shape[0], int(cy + R)), x0:min(shape[1], int(cx + R))]; r2 = ((Y - cy) ** 2 + (X - cx) ** 2) / (k * size) ** 2
        col = col / (light(col) + 1e-6); g = np.exp(-r2 * 2.2)[..., None] * 1.3 + .25 * np.exp(-r2 * .35)[..., None] * col; q = out[y0:y0 + Y.shape[0], x0:x0 + Y.shape[1]]; q[:] = np.maximum(q, np.clip(g * (.35 + .65 * np.minimum(1, d * 2.5)) * np.minimum(1, col * .8 + .25), 0, 1))
    return out


def fire03(c):
    pts, base = dots(c, .07); return same(np.maximum(frames(base, 4, 256, 23, far=.10, threads=1.0, hold=.25, hi=7, core=.4), sparks((256, 1024, 3), pts, 4, .9)), c)


def spark(c):
    pts, _ = dots(c, .03, 3); pal = palette(nd.gaussian_filter(c, (2, 2, 0)) * 4 / max(1e-6, (nd.gaussian_filter(c, (2, 2, 0)) * 4).max())); rng = np.random.default_rng(99)
    return same(sparks((512, 512, 3), [(y + rng.uniform(-.4, .4), x + rng.uniform(-.4, .4), pal(np.array([.8]))[0], d * rng.uniform(.5, 1.5)) for y, x, _, d in pts], 4, .5), c)


def thunder01(c):
    """A ball of light with arcs in it."""
    n = 512; rng = np.random.default_rng(97); soft = nd.median_filter(c, (5, 5, 1)); r = gas(soft, n, 97, far=.07, threads=.8, hi=10, core=.9, hold=.5); r = np.maximum(r, np.clip(np.stack([up(c[..., i], n) for i in range(3)], -1) * 1.1 - .55, 0, 1) / .55); lines = []; m = n * .5
    for i in range(11):
        t = i / 11 * 2 * np.pi + rng.uniform(-.2, .2); u = np.array([np.sin(t), np.cos(t)]); a = np.array([m, m * .98]) + u * n * .09; b = a + u * n * rng.uniform(.20, .31); q = bolt(a, b, rng, .17, 3); lines.append((q, 3.2, 1.))
        for _ in range(3): j = rng.integers(len(q) // 4, len(q) - 2); w = t + rng.choice([-1, 1]) * rng.uniform(.5, 1.1); e = q[j] + np.array([np.sin(w), np.cos(w)]) * n * rng.uniform(.05, .11); lines.append((bolt(q[j], e, rng, .2, 3), 1.6, .7))
    T = trace((n, n), lines); g = nd.gaussian_filter(T, 5) * .9; return same(np.clip(r + T[..., None] * np.array([.75, .95, 1.]) + g[..., None] * np.array([.25, .6, .9]), 0, 1), c)


def motion_blur(c):
    """The trail of a lightning sword: forked arcs that start at its edge."""
    k = 8; h, w = c.shape[:2]; rng = np.random.default_rng(98); L = light(c); lines = []; x0 = int(L.sum(0)[:w // 2].argmax()); H = L[3:-3, x0:x0 + 2].mean(1)
    for j in range(3): q = bolt((3 * k, (x0 + rng.uniform(-1, 1.5)) * k), ((h - 3) * k, (x0 + rng.uniform(-1, 1.5)) * k), rng, .10, 3); lines.append((q, k * (.55, .35, .25)[j], (1, .8, .6)[j]))
    for y in np.linspace(5, h - 5, 13) + rng.uniform(-1.2, 1.2, 13):
        e = np.array([np.clip(y + rng.uniform(-5, 5), 3, h - 3), w - rng.uniform(1.5, 10)]); q = bolt((y * k, x0 * k), e * k, rng, .12, 3); n = len(q); [lines.append((q[i:i + n // 6 + 2], k * .42 * (1 - i / n) ** .6, 1 - .75 * i / n)) for i in range(0, n - 1, n // 6)]
        j = rng.integers(n // 4, n // 2); f = q[j] + np.array([rng.choice([-1, 1]) * rng.uniform(2, 5), rng.uniform(5, 11)]) * k; f = [np.clip(f[0], 2 * k, (h - 2) * k), min(f[1], (w - 1.5) * k)]; lines.append((bolt(q[j], f, rng, .15, 3), k * .2, .5))
    T = trace((h * k, w * k), lines); G = nd.gaussian_filter(T, k * .8); pal = palette(c); soft = np.stack([up(nd.gaussian_filter(c[..., i], 1.5), w * k, h * k) for i in range(3)], -1); return same(np.clip(pal((T + .8 * G) * L.max() * 1.2) + .5 * soft + (T[..., None] ** 2) * .45, 0, 1), c)


def streaks(n, h, rng, t, lo, hi, slope, along=3.):
    """Waves drawn out in the direction t (radians, up to the right); the picture goes on at its edges."""
    ky, kx = np.meshgrid(np.fft.fftfreq(h) * h, np.fft.fftfreq(n) * n, indexing='ij'); ky = ky * n / h; k = np.hypot(kx, ky); k[0, 0] = 1; w = np.where((k >= lo) & (k <= hi), k ** -slope, 0) * np.exp(-((kx * np.cos(t) - ky * np.sin(t)) / along) ** 2); f = np.fft.ifft2(w * np.fft.fft2(rng.standard_normal((h, n)))).real; return f / f.std()


def typhoon(c):
    """The wind of the twister: wisps and dust that fly round it."""
    n = 512; rng = np.random.default_rng(101); t = .29; L = up(nd.gaussian_filter(light(c), 2.5, mode=('nearest', 'wrap')), n); y, x = flow(n, 102, .012, 2, 10); at = lambda f: nd.map_coordinates(f, [y, x], order=1, mode='wrap')
    wisp = at(streaks(n, n, rng, t, 3, 60, 1.5, 2.5)); thread = at(streaks(n, n, rng, t, 20, 170, .9, 5)); dust = at(streaks(n, n, rng, t, 40, 250, .3, 30)); dust = np.clip(dust - 2.3, 0, 1.5) * np.clip(wisp + .6, 0, 1.5)
    m = np.exp(.40 * wisp + .32 * thread - .1); g = L * m + dust * .55 * np.clip(L / L.max() * 1.6, 0, 1); return same(np.repeat(g[..., None], 3, 2), c)


def jointspirit01(c):
    """The tail of a spirit and the rays of the twister."""
    rng = np.random.default_rng(103); B = np.stack([up(c[..., i], 1024, 128, soft=.5) for i in range(3)], -1); w = streaks(1024, 128, rng, 0, 8, 200, .9, 2.5); return same(B * np.exp(.55 * (1 - np.sqrt(w * w + .02) / .95))[..., None], c)


def rays(h, w, cy, cx, arms, core, halo=.10):
    """A sparkle drawn by formula: each arm (angle, length, width, light) is a needle that grows thin and fades towards its tip."""
    y, x = np.mgrid[0:h, 0:w] + .5; y -= cy; x -= cx; r = np.hypot(x, y); T = halo * np.exp(-r / (core * 3.2)) * np.clip(1 - r / (min(h, w) * .48), 0, 1) ** 1.5 + np.exp(-(r / core) ** 2)
    for t, far, wide, l in arms:
        c, q = np.cos(t), np.sin(t); u = x * c + y * q; v = np.abs(y * c - x * q); k = np.clip(1 - u / far, 0, 1) * (u > -core); T = T + l * k ** 1.15 * np.exp(-(v / (wide * (.16 + .84 * k ** 1.6))) ** 1.5)
    return T


def edge(n, k=10):
    """Black at the border, so that no square shows in the game."""
    i = np.clip((np.minimum(np.arange(n), np.arange(n)[::-1])) / k, 0, 1); return np.minimum(i[:, None], i[None])


def shiny01(c):
    """The white sparkle of every jewel, joint and aura: four long needles, four short ones between them."""
    n = 256; rg = np.random.default_rng(61); P = np.pi / 2; arms = [(i * P, n * .5, 9.5, 1.15) for i in range(4)] + [(i * P + P / 2, n * .20, 4.5, .55) for i in range(4)] + [(a, n * rg.uniform(.12, .26), 1.3, .30) for a in rg.uniform(0, 2 * np.pi, 22)]
    return same(np.clip(rays(n, n, n * .5, n * .5, arms, 15, .30), 0, 1.3)[..., None] * np.ones(3), c) * edge(n)[..., None]


def shiny03(c):
    """The violet one: a bright pillar across a long blue beam with threads."""
    h, w = 64, 512; base = np.stack([up(c[..., i], w, h, .8) for i in range(3)], -1); rg = np.random.default_rng(62); g = nd.gaussian_filter(rg.standard_normal((h, w)), (.7, 60)); g /= g.std(); x = np.abs(np.arange(w) + .5 - w / 2) / (w / 2); y = np.abs(np.arange(h) + .5 - h / 2) / (h / 2)
    beam = np.exp(-(y[:, None] / (.07 + .26 * np.exp(-x[None] * 6))) ** 2) * np.clip(1 - x[None], 0, 1) ** .7
    pillar = np.exp(-(x[None] / .022) ** 2) * np.clip(1 - y[:, None], 0, 1) ** .6; return same(np.clip(base * (.55 * np.exp(.42 * g))[..., None] + beam[..., None] * np.array([.30, .12, .95]) * .6 + pillar[..., None] * np.array([.80, .55, 1.]), 0, 1), c)


def nskill(c):
    """Three waves: a sharp front edge, threads of light that trail behind it."""
    n = 256; base = np.stack([up(c[..., i], n, None, .5) for i in range(3)], -1); L = light(base); rg = np.random.default_rng(63); y, x = np.mgrid[0:n, 0:n] + .5; bow = x + 88 * np.abs((y - n / 2) / (n / 2)) ** 1.75; g = nd.gaussian_filter1d(rg.standard_normal(1200), 1.5); g /= g.std(); f = nd.gaussian_filter1d(rg.standard_normal(1200), .8); f /= f.std()
    t = np.interp(bow, np.arange(1200) * .5, g); v = np.interp((y - n / 2) * (1 + .004 * x) + n, np.arange(1200) * .5, f); front = np.clip(L - np.roll(L, -4, 1), 0, 1); front = nd.gaussian_filter(front, .8) / (front.max() + 1e-6)
    return same(np.clip(base * np.exp(.34 * t + .10 * v)[..., None] * 1.05 + front[..., None] * np.array([.55, .85, 1.]) * .75, 0, 1), c)


def ring(n, r, wide, seed, turns=3, threads=26, far=2.6):
    """A ring of light: a sharp line and threads that wind around it; r and wide are parts of the picture."""
    rg = np.random.default_rng(seed); a = np.linspace(0, 2 * np.pi, 361); L = []
    for i in range(threads):
        q = sum(rg.normal(0, 1) / k * np.sin(k * a + rg.uniform(0, 7)) for k in range(1, 6)) * wide * n * rg.uniform(.3, far) * .5; R = r * n + q; s0 = rg.integers(0, 360); k = rg.integers(60, 240); m = np.arange(s0, s0 + k) % 360; fade = np.sin(np.linspace(0, np.pi, k))
        P = np.stack([n / 2 + R[m] * np.sin(a[m]), n / 2 + R[m] * np.cos(a[m])], 1)
        for b0 in range(0, k - 6, 6): L.append((P[b0:b0 + 7], .8, .55 * fade[b0] * rg.uniform(.5, 1)))
    y, x = np.mgrid[0:n, 0:n] + .5; d = np.hypot(x - n / 2, y - n / 2) - r * n
    return np.maximum(trace((n, n), L), np.exp(-(d / (wide * n * .28)) ** 2)) + .22 * np.exp(-np.abs(d) / (wide * n * 2.2))


def curer(c):
    """The green ring of healing and of the elf's gifts."""
    n = 256; T = ring(n, .366, .020, 71, threads=70, far=3.2) * edge(n, 16); return same(T[..., None] * np.array([.05, .72, .22]) * 1.1 + np.clip(T - .8, 0, 1)[..., None] * np.array([.5, .5, .5]), c)


def sou01(c):
    """The circle under a hero who appears: two rings, threads that wind between them, the old wisps of light."""
    n = 256; base = np.stack([up(c[..., i], n, None, .6) for i in range(3)], -1); y, x = np.mgrid[0:n, 0:n] + .5; d = np.hypot(x - n / 2, y - n / 2) / n; inside = np.clip((d - .222) / .01, 0, 1) * np.clip((.424 - d) / .01, 0, 1)
    T = ring(n, .433, .020, 72, threads=50) + ring(n, .213, .016, 73, threads=26) + .8 * inside * ring(n, .325, .030, 75, threads=90, far=4.5) * (1 - np.exp(-((d - .325) / .012) ** 2)); T = T * edge(n, 8); g = nd.gaussian_filter(np.random.default_rng(76).standard_normal((n, n)), (9, .8)); g /= g.std()
    return same(np.clip(T[..., None] * np.array([.0, .78, .95]) + np.clip(T - .85, 0, 1)[..., None] * .8 + base * (inside * np.exp(.5 * g))[..., None] * 1.1, 0, 1), c)


TABLE = {f.__name__.lower(): f for f in (fire01, fire02, fire03, fire04, flame01, smoke01, lightning, jointthunder01, jointspirit01, poundingball, motion_blur, motion_blur_r, motion_blur_r2, spark, thunder01, typhoon, shiny01, shiny03, nskill, curer, sou01)}
PLACE = {'typhoon': 'effect/model/Storm01', 'curer': 'effect/model/Protect01', 'sou01': 'effect/model/Magiccircle01'}        # the others are in effect/sprite
if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in map(str.lower, sys.argv[3:] or TABLE):
        d = PLACE.get(k, 'effect/sprite'); names = {f.lower(): f for f in os.listdir(os.path.join(content, d))}; f = next(names[k + e] for e in ('.ozj', '.ozt') if k + e in names); c = np.asarray(mufiles.read(os.path.join(content, d, f)).convert('RGB'), float) / 255; r = TABLE[k](c)
        os.makedirs(os.path.join(out, d), exist_ok=True); Image.fromarray((np.clip(r, 0, 1) * 255 + .5).astype(np.uint8)).save(os.path.join(out, d, f + '.webp'), quality=93, method=6); print(k, c.shape, r.shape, 'light', round(c.mean(), 4), round(r.mean(), 4), flush=True)
