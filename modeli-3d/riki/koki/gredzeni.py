"""gredzeni.py <Content> <out Content> [008 009 012 013]: rings and necklaces.

The rings were a seven-sided nut with a flat picture of a stone, the necklaces a bent pipe.  Now: a round band with an engraved vine and ropes at its
edges, a cup and claws that hold a stone cut as in juveli.py, chains of real links, caps on the pendants.  Shapes, sizes and colors are the old ones.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image
import bmd, detail, mufiles
from zobeni import put, picture
from apali import pieces
from ozols import find
from juveli import stone, lay
from dziras import noise, smooth
PLACE = os.path.join('item', '13-helpers'); N = 512; I = {0: np.eye(4)}; unit = detail.unit
STRIP = {'band': (0, 388, 512, 76), 'rim': (0, 468, 168, 42), 'dark': (172, 468, 168, 42), 'light': (344, 468, 168, 42)}        # below the stones
NAMES = {'008': ('Ring01', 'ownring1'), '009': ('Ring02', 'ownring2'), '012': ('Necklace01', 'ownneck1'), '013': ('Necklace02', 'ownneck2')}


def uv(name, u, v): x, y, w, h = STRIP[name]; return np.stack([(x + 1.5 + np.asarray(u, float) * (w - 3)) / N, (y + 1.5 + np.asarray(v, float) * (h - 3)) / N], -1)


def soft(H):
    for k in (0, 1): H = H * .5 + (np.roll(H, 1, k) + np.roll(H, -1, k)) * .25
    return H


def metal(L, tint):
    """Polished metal: dark and light from L (0 to 1), in the color `tint` (its middle tone)."""
    L = np.clip(L, 0, 1.25)[..., None]; t = np.array(tint, float); return t * (.25 + 1.35 * L) + np.clip(L - .62, 0, 1) * (255 - t) * .95


def strips(a, tint, tint2=None, tint3=(150, 156, 164)):
    x, y, w, h = STRIP['band']; U, V = np.meshgrid((np.arange(w) + .5) / w, (np.arange(h) + .5) / h * 2 - 1); k = 9; s = U * k % 1; wave = .3 * np.sin(s * 2 * np.pi); H = np.zeros((h, w))      # an engraved vine: a stem with leaves
    px, py = w / k, h / 2; d = np.abs(V - wave) * py / np.hypot(1, .6 * np.pi * np.cos(s * 2 * np.pi) * py / px); H -= np.exp(-(d / 1.7) ** 2)
    for c, side in ((.25, -1), (.75, 1)):
        for o, r in ((-.1, .8), (.12, 1.)):
            dx, dy = (s - c - o) * px, (V - side * (-.12 - .1 * (o > 0))) * py; e, f = dx * .75 + dy * .66 * side, -dx * .66 * side + dy * .75; H -= np.exp(-((e / (6.5 * r)) ** 2 + (f / (3.1 * r)) ** 2) ** 2) * 1.1
    H *= np.abs(V) < .62; rope = np.abs(np.abs(V) - .8) < .15; H = np.where(rope, (np.sqrt(np.clip(1 - ((np.abs(V) - .8) / .15) ** 2, 0, 1)) * (.62 + .38 * np.sin(U * w / 7 * 2 * np.pi + V * 9))) * 1.5, H); H -= 1.1 * np.exp(-((np.abs(V) - .645) / .03) ** 2); gy, gx = np.gradient(soft(H))
    L = .44 + .1 * (noise(h, w, (30, 4), 41) - .5) - .62 * gy - .44 * gx + .12 * H - .12 * V + .2 * np.exp(-((V + .25) / .3) ** 2) * (.5 + .5 * np.sin(U * 2 * np.pi * 3)); a[y:y + h, x:x + w] = metal(L, tint)
    for name, t in (('rim', tint), ('dark', tint2 or np.array(tint) * .55), ('light', tint3)):
        x, y, w, h = STRIP[name]; U, V = np.meshgrid((np.arange(w) + .5) / w, (np.arange(h) + .5) / h); L = .34 + .5 * np.exp(-((V - .27) / .1) ** 2) + .16 * np.exp(-((V - .8) / .07) ** 2) - .24 * np.exp(-((V - .5) / .12) ** 2) + .1 * (noise(h, w, (40, 3), 43) - .5); a[y:y + h, x:x + w] = metal(L, t)


def skin(q, P, T, n, k, strip, closed=True, flip=False, crease=.55):
    """A net of n rows with k points each."""
    F = []
    for i in range(n if closed else n - 1):
        for j in range(k - 1): a, b, c, d = i * k + j, i * k + j + 1, ((i + 1) % n) * k + j + 1, ((i + 1) % n) * k + j; F += [(a, b, c), (a, c, d)]
    if flip: F = [(a, c, b) for a, b, c in F]
    put(q, I, 0, P, T, F, crease)


def wire(q, C, r, strip='rim', sides=6, closed=False, up=None, turn=0.):
    """A round wire through the points C."""
    C = np.asarray(C, float); n = len(C); r = np.broadcast_to(r, n); D = unit(np.roll(C, -1, 0) - np.roll(C, 1, 0)) if closed else unit(np.gradient(C, axis=0)); up = np.array(up if up is not None else (.3, .2, .93)); P, T = [], []; w = np.arange(sides + 1) / sides * 2 * np.pi + turn
    for i in range(n + (1 if closed else 0)):
        i_ = i % n; x = unit(np.cross(D[i_], up)); y = np.cross(D[i_], x)
        for j, a in enumerate(w): P.append(C[i_] + (x * np.cos(a) + y * np.sin(a)) * r[i_]); T.append(uv(strip, (i / max(1, n - 1)) % 1.0001, j / sides))
    skin(q, P, T, n + (1 if closed else 0), sides + 1, strip, False, False, .3)
    if not closed:
        for i, s in ((0, 1), (n - 1, -1)):
            if r[i] < .12: continue
            ring = [P[i * (sides + 1) + j] for j in range(sides)]; c = C[i] - D[i] * s * r[i] * .45; f = [(0, 1 + (j + 1) % sides, 1 + j) if s > 0 else (0, 1 + j, 1 + (j + 1) % sides) for j in range(sides)]; put(q, I, 0, [c] + ring, [uv(strip, .5, .27)] + [uv(strip, .5, .1 + .4 * (j % 2)) for j in range(sides)], f, .2)


def turn(q, c, axis, rows, strip='rim', n=16, side=None, squash=1.):
    """A body of revolution: rows = (along the axis, radius, v)."""
    axis = unit(np.array(axis, float)); x = unit(np.cross(axis, side if side is not None else (.3, .2, .93))); y = np.cross(axis, x); P, T = [], []
    for z, r, v in rows:
        for j in range(n + 1): a = j / n * 2 * np.pi; P.append(c + axis * z + x * r * np.cos(a) + y * r * squash * np.sin(a)); T.append(uv(strip, j / n, v))
    skin(q, P, T, len(rows), n + 1, strip, False, False, .6)


def drop(q, c, r, strip='rim'): turn(q, np.array(c), (0, .2, 1), [(-r, r * .05, .9), (-r * .7, r * .7, .75), (0, r, .5), (r * .7, r * .7, .3), (r, r * .05, .22)], strip, 7)


def chain(q, C, links, half, thick, strip='rim'):
    """Links along a closed line through the points C; every second one stands on its edge."""
    C = np.asarray(C, float); n = len(C); t = np.linspace(0, n, 400, endpoint=False); i = t.astype(int); f = (t - i)[:, None]; a, b, c, d = (C[(i + k) % n] for k in (-1, 0, 1, 2)); S = .5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - d) * f ** 2 + (3 * b - a - 3 * c + d) * f ** 3); long = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.r_[S, S[:1]], axis=0), axis=1))]; mid = S.mean(0); flat = np.linalg.svd(S - mid)[2][2]; step = long[-1] / links
    for k in range(links):
        at = (k + .5) * step; p = np.array([np.interp(at, long[:-1], S[:, j]) for j in range(3)]); e = np.array([np.interp((at + .6) % long[-1], long[:-1], S[:, j]) for j in range(3)]); d = unit(e - p); s = unit(np.cross(d, flat)); u = np.cross(d, s); s, u = (s, u) if k % 2 else (unit(s + u * .25), unit(u - s * .25)); s = s if k % 2 else u; w = np.arange(8) / 8 * 2 * np.pi; l = step * .5 + thick * 1.6
        wire(q, [p + d * np.sign(np.cos(a)) * (max(0, l - half) + half * abs(np.cos(a))) * (abs(np.cos(a)) > .05) + s * half * np.sin(a) for a in w], thick, strip, 4, True, np.cross(d, s), np.pi / 4)
    return S


def band(q, mid, top, back=5.7, out=8.9):
    """The ring itself: round, widest under the stone; `top` = the angle of the stone, mid = its middle."""
    n = 44; w = np.arange(n + 1) / n * 2 * np.pi; P, T, P2, T2 = [], [], [], []
    for k, a in enumerate(w):
        d = (a - top + np.pi) % (2 * np.pi) - np.pi; near = smooth(1.25, .2, abs(d)); wide = 2.75 + 2. * near; r1 = out + .35 * near; e = np.array([np.cos(a), np.sin(a), 0]); row = [(-.97, r1 - .5, .02), (-.9, r1 - .18, .07), (-.72, r1 + .02, .15), (-.35, r1 + .2, .33), (.35, r1 + .2, .67), (.72, r1 + .02, .85), (.9, r1 - .18, .93), (.97, r1 - .5, .98)]
        for z, r, v in row: P.append(mid + e * r + np.array([0, 0, z * wide])); T.append(uv('band', k / n, v))
        for z, r, v in ((.97, r1 - .5, .2), (1, (back + r1) / 2, .36), (.97, back + .45, .5), (.7, back + .03, .62), (-.7, back + .03, .4), (-.97, back + .45, .5), (-1, (back + r1) / 2, .36), (-.97, r1 - .5, .2)): P2.append(mid + e * r + np.array([0, 0, z * wide])); T2.append(uv('rim', k / n * 3 % 1.0001, v))
    skin(q, P, T, n + 1, 8, 'band', False, True, .5); skin(q, P2, T2, n + 1, 8, 'rim', False, True, .5)


def parts(q):
    P = np.array([v[2:5] for v in q.v], float); out = []
    for g in pieces(q, P):
        fs = [q.f[x] if isinstance(x, (int, np.integer)) else x for x in g]; i = sorted({a for f in fs for a in f[0][:3]}); at = {a: k for k, a in enumerate(i)}; out.append((P[i], np.array([[at[a] for a in f[0][:3]] for f in fs]), np.array([[q.t[a][:2] for a in f[2][:3]] for f in fs])))
    return out


def rim(P, F):
    """The two points of a double pyramid and the corners between them, in order round its axis."""
    count = np.bincount(F.ravel(), minlength=len(P)); tips = np.argsort(-count)[:2]; r = [i for i in range(len(P)) if i not in tips]; c = P[r].mean(0); d = unit(P[tips[0]] - P[tips[1]]); x = unit(np.cross(d, (.3, .2, .93))); y = np.cross(d, x); r.sort(key=lambda i: np.arctan2((P[i] - c) @ y, (P[i] - c) @ x)); return tips, r, c, d


def ring1(q, old, image):
    _, (P, F, T) = parts(q); tips, r, c, d = rim(P, F); d = d if (c - np.array([0, .6, 3.])) @ d > 0 else -d; clear(q); mid = np.array([0., .6, 3.]); band(q, mid, np.arctan2(d[1], d[0])); polys, im, was, now = stone(P, F, T, old, dict(edge=.03, point=.05, tilt=.12, deep=.8), 384); image[:384, :384] = im; lay(q, 0, polys, N); print('stone', was, now)
    turn(q, c, d, [(-6., 2.6, .9), (-4.4, 2.9, .7), (-3., 4.0, .5), (-1.9, 5.4, .36), (-1.35, 6.0, .26), (-1.05, 6.05, .2), (-1.15, 5.5, .1), (-2.2, 4.3, .55)], 'rim', 20)
    for i, j in zip(r, r[1:] + r[:1]):                       # claws between the corners
        m = (P[i] + P[j]) / 2; o = unit(m - c - d * ((m - c) @ d)); R = (m - c) @ o; h = (m - c) @ d; wire(q, [c - d * 1.9 + o * 5.2, c - d * .5 + o * (max(R, 5.4) + .55), m + o * .75 + d * .3, m + o * .2 + d * 1.35, m - o * 1.0 + d * 2.2], [.62, .6, .55, .5, .42], 'rim', 6, False, np.cross(o, d))


def ring2(q, old, image):
    (P, F, T), = parts(q); clear(q); mid = np.array([0., .6, 3.]); a, b, c_ = np.array([-9.6, 8.2, -2.3]), np.array([-.4, 12.6, -2.3]), np.array([-9.6, 8.2, 8.2]); x = unit(b - a); z = np.array([0, 0, 1.]); d = unit(np.cross(z, x)); c = (b + c_) / 2; half = np.linalg.norm(b - a) / 2; band(q, mid, np.arctan2(d[1], d[0]))
    def sq(r, h, k=4.6): return [c + d * h + (x * np.sign(np.cos(t)) * abs(np.cos(t)) ** (2 / k) + z * np.sign(np.sin(t)) * abs(np.sin(t)) ** (2 / k)) * r for t in np.arange(33) / 32 * 2 * np.pi]
    P2, T2, rows = [], [], [(half * .5, -4.2, .9), (half * .62, -3.0, .7), (half * .95, -1.9, .5), (half * 1.02, -1.4, .36), (half * 1.03, -.3, .3), (half * .99, .25, .24), (half * .9, .45, .2), (half * .8, .3, .1), (half * .76, -.5, .55)]
    for r, h, v in rows: P2 += sq(r, h, 5 if r > half * .7 else 3); T2 += [uv('rim', j / 32, v) for j in range(33)]
    skin(q, P2, T2, len(rows), 33, 'rim', False, True, .6)
    s, t = half * .8, half * .5; V = np.array([c + d * h + x * i * r + z * j * r for r, h in ((s, .05), (t, 1.9), (s * .55, -2.)) for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]); G = [(4, 5, 6), (4, 6, 7), (8, 10, 9), (8, 11, 10)] + [x_ for k in range(4) for o in [(k + 1) % 4] for x_ in ((k, o, 4 + o), (k, 4 + o, 4 + k), (8 + k, 8 + o, o), (8 + k, o, k))]
    face = np.array([f for f in range(len(F)) if T[f][:, 0].max() < .6 or 1]); g = old.mean(0).mean(0); green = T[[f for f in face if abs(np.cross(P[F[f][1]] - P[F[f][0]], P[F[f][2]] - P[F[f][0]]) @ d) > .96 * np.linalg.norm(np.cross(P[F[f][1]] - P[F[f][0]], P[F[f][2]] - P[F[f][0]])) and (P[F[f]] - c).mean(0) @ d > -.5]].reshape(-1, 2); lo, hi = green.min(0), green.max(0); lo, hi = lo + (hi - lo) * .2, hi - (hi - lo) * .2; w = lambda p: lo + (hi - lo) * np.clip([((p - c) @ x / s + 1) / 2, ((p - c) @ z / s + 1) / 2], 0, 1)
    polys, im, was, now = stone(V, np.array(G), np.array([[w(V[i]) for i in f] for f in G]), old, dict(edge=.05, point=.04, tilt=.1, deep=.8), 384); image[:384, :384] = im; lay(q, 0, polys, N); print('stone', was, now)
    for i in (-1, 1):
        for j in (-1, 1): e = unit(x * i + z * j); o = c + (x * i + z * j) * half * .86; wire(q, [o - d * 1.2 + e * .5, o + d * .1 + e * .55, o + d * 1. + e * .2, o + d * 1.45 - e * .7], [.75, .72, .66, .5], 'rim', 6, False, np.cross(e, d))


def neck1(q, old, image):
    loop, *gems = parts(q); clear(q); S = chain(q, middle(loop[0]), 30, .98, .31); places = [((0, 0), 288), ((288, 0), 192), ((288, 192), 192)]
    for (P, F, T), ((x, y), n) in zip(gems, places):
        tips, r, c, d = rim(P, F); k = np.linalg.norm(P[:, None] - S[None], axis=-1).min(1).argmin(); top = P[k]; long = unit(P.mean(0) - top); size = np.linalg.norm(np.ptp(P, 0)); polys, im, was, now = stone(P, F, T, old, dict(edge=.035, point=.05, tilt=.12, deep=.8), n); image[y:y + n, x:x + n] = im; lay(q, 0, polys, N, (x, y)); print('stone', was, now); hang(q, top, long, size, S)


def middle(P):
    """The line in the middle of the old pipe: three points a place, those of the first two places mixed."""
    P = P[[0, 3, 5, 1, 2, 4, *range(6, len(P))]]; return P.reshape(-1, 3, 3).mean(1)


def hang(q, top, long, size, S, strip='rim'):
    """A cap on the upper end of a stone and a loop from it to the chain."""
    r = .1 * size + .45; turn(q, top, long, [(-r * .9, .25, .9), (-r * .8, r * .42, .75), (-r * .2, r * .62, .5), (r * .5, r * 1.02, .36), (r * 1.25, r * 1.32, .26), (r * 1.4, r * 1.3, .2), (r * 1.3, r * 1.02, .6)], strip, 10); c = top - long * r * 1.5; s = S[np.linalg.norm(S - c, axis=1).argmin()]; e = unit(s - c + 1e-3); far = np.linalg.norm(s - c); u = unit(np.cross(e, long + .01)); n = max(1, int(round(far / 1.5)))
    w = np.arange(8) / 8 * 2 * np.pi
    for k in range(n): m = top - long * r * .7 + (s - top + long * r * .7) * (k + .5) / n; l = np.linalg.norm(s - top + long * r * .7) / n / 2 + .35; v = u if k % 2 else np.cross(e, u); wire(q, [m + e * l * np.cos(a) + v * .72 * np.sin(a) for a in w], .24, strip, 4, True, np.cross(e, v), np.pi / 4)


def neck2(q, old, image):
    loop, gem, *fangs = parts(q); clear(q); S = chain(q, middle(loop[0]), 30, .98, .31, 'dark'); P, F, T = gem; tips, r, c, d = rim(P, F); inner = c + (P - c) * .9; polys, im, was, now = stone(inner, F, T, old, dict(edge=.03, point=.045, tilt=.1, deep=.8), 384); image[:384, :384] = im; lay(q, 0, polys, N); print('stone', was, now); ring = []
    for i, j in zip(r, r[1:] + r[:1]): ring += [P[i] * (1 - t) + P[j] * t - (P[i] - c) * .05 * (t == 0) for t in (0, .12, .5, .88)]
    wire(q, ring, 1.05, 'rim', 7, True, d)
    for i in r: drop(q, P[i] - (P[i] - c) * .05, 1.35)
    k = np.linalg.norm(P[:, None] - S[None], axis=-1).min(1).argmin(); hang(q, P[k], unit(P.mean(0) - P[k]), np.linalg.norm(np.ptp(P, 0)) * .55, S)
    for P, F, T in fangs:
        e = np.linalg.norm(P[:, None] - S[None], axis=-1).min(1).argmin(); tip = P[e]; rest = P[[i for i in range(4) if i != e]]; end = rest.mean(0); long = unit(end - tip); l = np.linalg.norm(end - tip); R = np.linalg.norm(rest - end, axis=1).mean() * .62
        turn(q, tip, long, [(l * .1, .45, .2), (l * .3, R * .5, .23), (l * .55, R * .85, .27), (l * .78, R, .3), (l * .92, R * .82, .38), (l * 1.06, R * .4, .45), (l * 1.16, .03, .85)], 'light', 8); hang(q, tip + long * .6, long, l * .42, S, 'light')


def clear(q): q.v, q.n, q.t, q.f = [], [], [], []


if __name__ == '__main__':
    content, out = sys.argv[1:3]; old = np.asarray(picture(os.path.join(content, PLACE, '008'), 'ring').convert('RGB'), float)
    for k in sys.argv[3:] or NAMES:
        name, own = NAMES[k]; m = bmd.load(find(os.path.join(content, PLACE, k), name + '.bmd')); q = m.meshes[0]; image = np.zeros((N, N, 3)); strips(image, *{'008': ((118, 122, 130),), '009': ((118, 122, 130),), '012': ((150, 84, 190),), '013': ((170, 96, 196), (78, 86, 98))}[k])
        {'008': ring1, '009': ring2, '012': neck1, '013': neck2}[k](q, old, image); q.file, q.tex = own + '.jpg', 0; d = os.path.join(out, PLACE, k); os.makedirs(d, exist_ok=True); bmd.save(m, os.path.join(d, name + '.bmd')); mufiles.write(Image.fromarray(np.uint8(np.clip(image, 0, 255))), os.path.join(d, own + '.ozj')); print(k, len(q.f))
