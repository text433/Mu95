"""dziras.py <Content> <out Content> [001 002 ... gems]: potions and the apple, things everyone carries.

A potion was a box of 28 faces with a picture of 32 dots.  Now it is a flask: a thick foot, rounded edges, a shoulder, a neck with a lip, a cork,
gold hoops with an engraved line.  The height of the liquid, the sizes, the places and the colors are the old ones.  All seven share one picture, ownflask.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image, ImageFilter
import bmd, detail, mufiles
from zobeni import put
from ozols import find
PLACE = os.path.join('item', '14-potions'); N = 512; I = np.eye(4)
smooth = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
# strips of the picture: left, top, width, height
STRIP = {'red': (0, 0, 128, 400), 'blue': (128, 0, 128, 400), 'green': (256, 0, 128, 400), 'gold': (384, 0, 128, 96), 'cork': (384, 96, 128, 96), 'top': (384, 192, 128, 128), 'lip': (384, 320, 128, 40), 'foot': (384, 360, 128, 40)}
COLOR = {'red': (222, 8, 8), 'blue': (14, 14, 226), 'green': (16, 140, 12)}
LINE = .5       # where the liquid ends in its strip


def uv(name, u, v):
    """u, v from 0 to 1 (v from below) in a strip, half a dot inside."""
    x, y, w, h = STRIP[name]; return np.stack([(x + 1.5 + np.asarray(u) * (w - 3)) / N, (y + h - 1.5 - np.asarray(v) * (h - 3)) / N], -1)


def noise(h, w, cell, seed):
    r = np.random.default_rng(seed).random((max(2, int(h / cell[1])) , max(2, int(w / cell[0])))); return np.asarray(Image.fromarray(np.uint8(r * 255)).resize((w, h), Image.BICUBIC), float) / 255


def glass(c):
    """One side of a flask: liquid in the lower half, dark empty glass over it, and a window mirrored in both."""
    w, h = STRIP['red'][2:]; c = np.array(c, float); u = (np.arange(w) + .5) / w * 2 - 1; v = 1 - (np.arange(h) + .5) / h; U, V = np.meshgrid(u, v); L = np.clip(V / LINE, 0, 1); G = np.clip((V - LINE) / (1 - LINE), 0, 1)
    deep = 1 - .12 * np.abs(U) ** 2.4; body = deep * (.58 + .42 * smooth(0, .7, L)); glow = np.exp(-((L - .13) / .07) ** 2) * np.exp(-(U / .62) ** 4) * .36; cloud = (noise(h, w, (26, 40), 3) - .5) * .16; liquid = c * (body + glow + cloud)[..., None] + np.array([255, 235, 215]) * (glow * .16)[..., None]
    empty = np.array([24, 30, 31]) * (1.1 - .45 * np.abs(U) ** 2)[..., None] + c * (.2 * np.exp(-G * 5))[..., None]; a = np.where((V < LINE)[..., None], liquid, empty)
    near = (V - LINE) * h; bow = near - 2.2 * (1 - U * U)
    a += np.array([1., .95, .9]) * (np.exp(-(bow / 1.5) ** 2) * 120)[..., None] + c * (np.exp(-((bow + 5) / 3.2) ** 2) * .3)[..., None]; a *= 1 - .45 * np.exp(-((bow - 4) / 2.2) ** 2)[..., None]
    rg = np.random.default_rng(8)
    for _ in range(15):                                      # bubbles
        x, y, r = rg.uniform(-.72, .8), rg.uniform(.1, .47), rg.uniform(1.3, 3.1); d = np.hypot((U - x) * w / 2, (V - y) * h); e = np.hypot((U - x) * w / 2 + r * .4, (V - y) * h - r * .4); a += 46 * np.exp(-((d - r) / .8) ** 2)[..., None]; a += 120 * np.exp(-(e / (r * .42)) ** 2)[..., None]
    def pane(x0, x1, y0, y1, s=.05):                       # a soft bright pane
        return smooth(x0 - s, x0 + s, U) * smooth(x1 + s, x1 - s, U) * smooth(y0 - .012, y0 + .012, V) * smooth(y1 + .012, y1 - .012, V)
    light = pane(-.74, -.5, .1, .46) * .34 + pane(.66, .76, .08, .47, .03) * .12
    light += pane(-.56, .1, LINE + .03, LINE + .2) * (1 - .5 * smooth(LINE + .03, LINE + .2, V)) * (.9 - .75 * np.exp(-((U + .2) / .035) ** 2) ) + pane(-.56, -.38, LINE + .225, .9) * .5 + pane(.5, .62, LINE + .05, .84, .03) * .3
    light += (np.exp(-((np.abs(U) - .965) / .035) ** 2)) * (.2 + .14 * G); light = light[..., None]
    a = a * (1 - light) + np.array([248, 252, 250]) * light; a *= (.55 + .45 * smooth(0, .05, V))[..., None]; return a


def picture():
    a = np.zeros((N, N, 3))
    def lay(name, b): x, y, w, h = STRIP[name]; a[y:y + h, x:x + w] = b
    for k, c in COLOR.items(): lay(k, glass(c))
    w, h = STRIP['gold'][2:]; u = (np.arange(w) + .5) / w * 2 - 1; v = (np.arange(h) + .5) / h * 2 - 1; U, V = np.meshgrid(u, v)
    shine = .46 + .74 * np.exp(-((U + .05) / .48) ** 2) + .18 * np.exp(-((np.abs(U) - .93) / .05) ** 2); round_ = 1 - .5 * np.clip(V, 0, 1) ** 1.6 - .12 * np.clip(-V, 0, 1); zig = np.abs(((U * 4) % 2) - 1) * .5 - .25; cut = np.exp(-((V * .9 - zig) / .055) ** 2); ridge = np.exp(-((V * .9 - zig + .1) / .05) ** 2); edge = np.exp(-((np.abs(V) - .62) / .05) ** 2); lip = np.exp(-((np.abs(V) - .76) / .06) ** 2)
    L = shine * round_ * (1 - .5 * cut * (np.abs(V) < .55) - .55 * edge) + .16 * ridge * shine * (np.abs(V) < .55) + .2 * lip * shine + (noise(h, w, (3, 3), 5) - .5) * .05; t = np.clip(L, 0, 1.25)[..., None]
    lay('gold', np.array([42, 22, 6]) + t ** .9 * np.array([212, 176, 96]) + np.clip(t - .68, 0, 1) * np.array([40, 120, 230]))
    w, h = STRIP['cork'][2:]; f = .5 * noise(h, w, (5, 4), 11) + .3 * noise(h, w, (12, 6), 12) + .2 * noise(h, w, (2, 2), 13); pore = .5 * smooth(.66, .82, noise(h, w, (4, 3), 14)); V = np.linspace(-1, 1, h)[:, None]; U = np.linspace(-1, 1, w)[None]
    lay('cork', (np.array([214, 182, 138]) * (.76 + .48 * f - .42 * pore)[..., None]) * ((1 - .28 * np.clip(V, 0, 1) ** 2) * (.72 + .36 * np.exp(-((U + .1) / .6) ** 2)))[..., None])
    w, h = STRIP['top'][2:]; U, V = np.meshgrid(np.linspace(-1, 1, w), np.linspace(-1, 1, h)); r = np.hypot(U, V); f = .5 * noise(h, w, (6, 6), 21) + .5 * noise(h, w, (3, 3), 22); pore = .6 * smooth(.68, .82, noise(h, w, (5, 5), 24)); lay('top', np.array([226, 198, 154]) * (.66 + .56 * f - .4 * pore - .22 * smooth(.72, .98, r))[..., None])
    w, h = STRIP['lip'][2:]; U, V = np.meshgrid(np.linspace(-1, 1, w), np.linspace(-1, 1, h)); lay('lip', np.array([196, 224, 214]) * (.42 + .62 * np.exp(-((V + .25) / .3) ** 2) * (.55 + .45 * np.exp(-((U + .2) / .5) ** 2)))[..., None])
    w, h = STRIP['foot'][2:]; lay('foot', np.full((h, w, 3), (30, 20, 22)))
    return Image.fromarray(np.uint8(np.clip(a, 0, 255))).filter(ImageFilter.UnsharpMask(1, 40, 2))


def angles(s, per):
    """Angles round a flask with s sides, closer together at its edges, and the place of each within its side (0 to 1)."""
    f = {6: [0, .07, .2, .5, .8, .93, 1], 5: [0, .09, .3, .7, .91, 1], 4: [0, .25, .5, .75, 1]}[per]; return [[(k + x - .5) * 2 * np.pi / s for x in f] for k in range(s)], f


def lathe(q, c, s, per, rows, start=0., crease=.8):
    """rows = (z, distance to the middle of a side, sharpness, strip, v): a ring each; a new strip begins where the name changes."""
    sides, f = angles(s, per); face = np.arange(s) * 2 * np.pi / s
    def ring(a, p, t): k = np.clip(np.cos(np.subtract.outer(t, face)), 0, 1) ** p; top = (np.clip(np.cos(face), 0, 1) ** p).sum(); return a * (k.sum(-1) / top) ** (-1 / p)
    P, T, F = [], [], []
    for r0, r1 in zip(rows, rows[1:]):
        if r0[3] != r1[3] and r1[3] != '+': continue
        name = r0[3] if r0[3] != '+' else r0[5]
        for t in sides:
            t = np.array(t); i = len(P)
            for z, a, p, _, v, *_x in (r0, r1): r = ring(a, p, t); P += [(c[0] + x * np.cos(w + start), c[1] + x * np.sin(w + start), z) for x, w in zip(r, t)]; T += list(uv(name, .5 + (np.array(f) - .5) * (.88 if s == 4 and p <= 3 else 1), np.full(len(f), v)))
            n = len(f); F += [x for j in range(n - 1) for x in ((i + j, i + j + 1, i + n + j + 1), (i + j, i + n + j + 1, i + n + j))]
    put(q, [I], 0, P, T, F, crease)


def lid(q, c, s, per, z, a, p, name, up=True, start=0., dome=0.):
    sides, f = angles(s, per); t = np.concatenate([x[:-1] for x in sides]); face = np.arange(s) * 2 * np.pi / s; k = (np.clip(np.cos(np.subtract.outer(t, face)), 0, 1) ** p).sum(-1); r = a * (k / (np.clip(np.cos(face), 0, 1) ** p).sum()) ** (-1 / p); x = np.stack([np.cos(t + start), np.sin(t + start)], -1) * r[:, None]
    P = [(c[0], c[1], z + dome)] + [(c[0] + u, c[1] + v, z) for u, v in x]; T = [uv(name, .5, .5)] + [uv(name, .5 + u / a * .36, .5 + v / a * .36) for u, v in x]; n = len(x); put(q, [I], 0, P, T, [(0, i + 1, (i + 1) % n + 1) if up else (0, (i + 1) % n + 1, i + 1) for i in range(n)], .7)


def flask(q, c, s, per, color, body, mouth, cork, hoops, start, sharp):
    """body = [(z, a, sharpness, v)] up to the lip; mouth = (z, a); cork = (z of its top, a); hoops = [(z0, z1, a below, a above)]."""
    lathe(q, c, s, per, [(z, a, p, color, v) for z, a, p, v in body], start); lid(q, c, s, per, body[0][0], body[0][1], body[0][2], 'foot', False, start); z, a = mouth; r = a * .16
    lathe(q, c, 4, 4, [(z - r * .2, a * .98, 2, 'lip', 0), (z + r * .5, a + r * 1.5, 2, 'lip', .3), (z + r * 1.8, a + r * 1.7, 2, 'lip', .6), (z + r * 2.9, a + r * .8, 2, 'lip', .85), (z + r * 3, cork[1] * .9, 2, 'lip', 1)], start)
    top, b = cork; z += r * 2.6; lathe(q, c, 4, 4, [(z, b * .9, 2, 'cork', 0), (top - b * .2, b * 1.06, 2, 'cork', .86), (top, b * .88, 2, 'cork', 1)], start); lid(q, c, 4, 4, top, b * .88, 2, 'top', True, start, b * .05)
    for z0, z1, a0, a1 in hoops:
        h = z1 - z0; at = lambda t: a0 + (a1 - a0) * t; lathe(q, c, s, per, [(z0, at(0), sharp, 'gold', 0), (z0 + h * .04, at(.04) + .75, sharp, 'gold', .07), (z0 + h * .16, at(.16) + 1.0, sharp, 'gold', .17), (z0 + h * .5, at(.5) + 1.0, sharp, 'gold', .5), (z1 - h * .16, at(.84) + 1.0, sharp, 'gold', .83), (z1 - h * .04, at(.96) + .75, sharp, 'gold', .93), (z1, at(1), sharp, 'gold', 1)], start)


def profile(points, line, top, sharp, soft):
    """Points (z, a) with a foot; v follows the liquid: half the strip below it, half above."""
    v = lambda z: z / line * LINE if z <= line else LINE + (z - line) / (top - line) * (1 - LINE); return [(z, a, sharp + (soft - sharp) * smooth(line * .95, top, z), float(v(z))) for z, a in points]


def potion(k):
    color = 'green' if k == '008' else 'red' if k < '004' else 'blue'
    if k in ('001', '004'):
        top = 21.9; p = [(0, 4.3), (.35, 4.85), (1.1, 5.18), (7, 5.24), (12.2, 5.2), (13., 5.12), (14.2, 4.84), (15.8, 4.3), (17.6, 3.66), (19.2, 3.05), (20.6, 2.62), (top, 2.42)]
        return lambda q: flask(q, (0, 4.33), 4, 5, color, profile(p, 13., top, 11, 2), (top, 2.42), (27.3, 2.3), [], 0, 11)
    if k in ('002', '005'):
        top = 25.9; p = [(0, 4.3), (.35, 4.85), (1.1, 5.18), (9, 5.24), (18., 5.22), (21.4, 5.18), (22.5, 4.98), (23.5, 4.3), (24.3, 3.3), (24.9, 2.66), (top, 2.42)]
        return lambda q: flask(q, (0, 4.33), 4, 5, color, profile(p, 18.6, top, 11, 2), (top, 2.42), (30.9, 2.3), [(3.3, 7.3, 5.05, 5.05)], 0, 11)
    if k in ('003', '006'):
        d = 0 if k == '003' else -.8; top = 31.8 + d; s = 8.36; p = [(0, s - 1.3), (.5, s - .5), (1.5, s), (12, s + .1), (22. + d, s + .02), (23.3 + d, s - .25), (24.6 + d, s - .95), (26.3 + d, 7.1), (28.2 + d, 5.8), (29.8 + d, 4.75), (30.9 + d, 4.15), (top, 3.9)]
        return lambda q: flask(q, (-1.72, .88), 6, 5, color, profile(p, 23.2 + d, top, 22, 2), (top, 3.9), (37.2 + d, 3.75), [(3.3, 7.1, s, s), (17.1 + d, 19.4 + d, s, s)], np.pi / 6, 22)
    top = 29.6; p = [(0, 5.0), (.3, 5.7), (1.6, 6.5), (4., 7.55), (6.6, 8.15), (9.2, 8.35), (11.6, 8.05), (13.6, 7.1), (15.3, 5.75), (16.8, 4.5), (18.4, 3.6), (20.4, 3.05), (24, 2.68), (top, 2.5)]
    return lambda q: flask(q, (0, 0), 4, 6, color, profile(p, 15., top, 2, 2), (top, 2.5), (34.4, 2.2), [(1.3, 3.7, 6.35, 7.4), (10.7, 12.9, 8.25, 7.5)], np.pi / 6, 2)     # the round one


def apple_picture():
    """256 x 256: the skin above (u round it, v from its stalk down to the flower), stalk and leaf below."""
    w, h = 256, 192; a = np.zeros((256, 256, 3)); U, V = np.meshgrid((np.arange(w) + .5) / w, (np.arange(h) + .5) / h); wrap = lambda f: f * smooth(0, .12, U) + f[:, ::-1] * (1 - smooth(0, .12, U)); s1, s2 = wrap(noise(h, w, (3, 90), 31)), wrap(noise(h, w, (9, 120), 32)); c = np.array([178, 4, 4]) * (1.02 - .1 * (s1 - .5) - .3 * (s2 - .5) - .5 * smooth(.62, 1, V))[..., None]
    gold = np.clip((smooth(.17, .05, V) * .9 + smooth(.3, .1, V) * .35 * s1), 0, 1)[..., None]; c = c * (1 - gold) + np.array([156, 84, 20]) * gold; c *= (1 - .55 * smooth(.07, 0, V) - .5 * smooth(.93, 1, V))[..., None]; rg = np.random.default_rng(4)
    for _ in range(190): x, y = rg.random(), rg.beta(1.5, 2.2) * .8 + .06; d = np.hypot((U - x) * w * max(.2, np.sin(np.pi * y)), (V - y) * h); c += np.exp(-(d / rg.uniform(.7, 1.2)) ** 2)[..., None] * np.array([56, 46, 24]) * rg.uniform(.3, 1)
    for x in (.3, .8): d = np.hypot((U - x) / .055, (V - .25) / .05); c += (smooth(1.25, .5, d) * 190 + np.exp(-(np.hypot((U - x) / .1, (V - .3) / .12)) ** 2) * 34)[..., None] * np.array([1, .96, .93])
    a[:192] = c; x, y = np.meshgrid(np.linspace(-1, 1, 64), np.linspace(-1, 1, 64)); a[192:, :64] = np.array([58, 38, 20]) * (1.1 - .5 * np.abs(x) + .5 * (noise(64, 64, (3, 20), 6) - .5))[..., None]
    x, y = np.meshgrid(np.linspace(0, 1, 192), np.linspace(-1, 1, 64)); side = np.exp(-(((x - np.abs(y) * .35) * 7 % 1 - .5) / .13) ** 2); a[192:, 64:] = np.array([20, 84, 20]) * (.8 + .5 * (noise(64, 192, (6, 5), 7) - .5) + .24 * np.abs(y) - .0 * x)[..., None] + (np.exp(-(y / .07) ** 2) * 44 + side * 20)[..., None] * np.array([.7, 1, .5]); return Image.fromarray(np.uint8(np.clip(a, 0, 255)))


def apple(content):
    """Round, with five soft ribs, a hollow for a bent stalk, and a leaf that is not a flat card."""
    m = bmd.load(find(os.path.join(content, PLACE, '000'), 'Potion01.bmd')); q = m.meshes[1]; q.v, q.n, q.t, q.f = [], [], [], []; q.file, q.tex = 'ownapple.jpg', 0; m.meshes = [q]; mid = np.array([-3.43, -12.98, -.15]); n = 30
    # (radius, height along the stalk) from the stalk down to the flower; y is up here
    rows = [(.25, 5.0), (1.0, 5.1), (2.0, 5.75), (3.3, 6.75), (4.9, 7.3), (6.6, 6.9), (8., 5.5), (8.8, 3.2), (8.95, .6), (8.5, -2.), (7.5, -4.5), (6.1, -6.3), (4.6, -7.35), (3.2, -7.7), (1.9, -7.3), (.3, -6.5)]; w = np.arange(n + 1) / n * 2 * np.pi; P, T, F = [], [], []
    for k, (r, y) in enumerate(rows):
        rib = np.cos(5 * w + .6); low = smooth(1, -7.5, y); R = r * (1 + .025 * rib + .05 * rib * low); P += list(np.stack([mid[0] + R * np.cos(w), mid[1] + y + .35 * rib * (low + smooth(5, 7, y) * .8), mid[2] - R * np.sin(w)], -1)); T += [((a / (2 * np.pi) * 253 + 1.5) / 256, (k / (len(rows) - 1) * 189 + 1.5) / 256) for a in w]
    for k in range(len(rows) - 1): F += [x for j in range(n) for i in [k * (n + 1) + j] for x in ((i, i + n + 1, i + n + 2), (i, i + n + 2, i + 1))]
    put(q, [I], 0, P, T, F, .5)
    way = [np.array(p) for p in ((0, 4.7, 0), (.1, 6.6, .1), (.45, 8.4, .3), (1.1, 10., .5), (2.0, 11.3, .6))]; P, T, F = [], [], []; rad = [.55, .42, .4, .5, .72]
    for k, (p, r) in enumerate(zip(way, rad)):
        d = way[min(k + 1, 4)] - way[max(k - 1, 0)]; d /= np.linalg.norm(d); x = np.cross(d, (0, 0, 1)); x /= np.linalg.norm(x); y = np.cross(d, x); P += [mid + p + (x * np.cos(a) + y * np.sin(a)) * r for a in np.arange(8) / 7 * 2 * np.pi]; T += [((2 + 60 * j / 7) / 256, (254 - 60 * k / 4) / 256) for j in range(8)]
    for k in range(4): F += [x for j in range(7) for i in [k * 8 + j] for x in ((i, i + 8, i + 9), (i, i + 9, i + 1))]
    P.append(mid + way[-1] + np.array([.12, .16, .02])); T.append((32 / 256, 200 / 256)); F += [(len(P) - 1, 33 + j, 32 + j) for j in range(7)]; put(q, [I], 0, P, T, F, .5)
    a, b = np.array([.5, 8.2, .3]), np.array([8.2, 11.3, -2.6]); d = b - a; long = np.linalg.norm(d); d /= long; up = np.array([-.25, 1., .2]); side = np.cross(d, up); side /= np.linalg.norm(side); up = np.cross(side, d); P, T, F = [], [], []; m_, k_ = 9, 5
    for i in range(m_):
        t = i / (m_ - 1); wide = 3.1 * np.sin(np.pi * min(1, t * .92 + .04) ** .8) ** .9 + .05; c = a + d * long * t + up * (2.1 * np.sin(np.pi * t * .8) - 1.1 * t * t)
        for j in range(k_): s = j / (k_ - 1) * 2 - 1; P.append(mid + c + side * wide * s + up * (abs(s) ** 1.5 * .28 * wide + .14 * np.sin(t * 17 + s) * abs(s))); T.append(((66 + 187 * t) / 256, (193.5 + 61 * (s + 1) / 2) / 256))
    for i in range(m_ - 1): F += [x for j in range(k_ - 1) for o in [i * k_ + j] for x in ((o, o + k_, o + k_ + 1), (o, o + k_ + 1, o + 1))]
    put(q, [I], 0, P, T, F, .3); put(q, [I], 0, np.array(P) - up * .1, T, [(x, z, y) for x, y, z in F], .3); return m


def make(content, k):
    path = find(os.path.join(content, PLACE, k), {'008': 'Antidote01'}.get(k, 'Potion%02d' % (int(k) + 1)) + '.bmd'); m = bmd.load(path); q = m.meshes[0]; q.v, q.n, q.t, q.f = [], [], [], []; q.file = 'ownflask.jpg'; m.meshes = [q]; potion(k)(q); return m, os.path.basename(path)


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or ('000', '001', '002', '003', '004', '005', '006', '008'):
        m, name = make(content, k) if k != '000' else (apple(content), 'Potion01.bmd'); folder = os.path.join(out, PLACE, k); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, name)); print(k, name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
    mufiles.write(picture(), os.path.join(out, PLACE, '001', 'ownflask.ozj'))
    mufiles.write(apple_picture(), os.path.join(out, PLACE, '000', 'ownapple.ozj'))
