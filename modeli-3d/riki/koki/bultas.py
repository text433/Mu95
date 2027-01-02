"""bultas.py <Content> <out Content> [Arrow01 ...]: the arrows of the bows and crossbows, all ten kinds.

The old ones had 4 to 30 faces and pictures of 16 to 32 dots.  Now the plain arrow has a shaft, a forged head and feathers; the saw has ground teeth; the
arrows of light are forked lightning, a beam with threads, a bent blade; the arrow of nature is a round vine with leaves and petals.  Every arrow keeps
its place, length, color and direction (they fly towards -y).
"""
import os, sys        # needs scipy
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image
import bmd, detail, mufiles, burvestibas as b
MODELS = os.path.join('effect', 'model'); nd = b.nd
unit = lambda v: np.asarray(v, float) / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


class Part:
    """A mesh that is filled with points in the space of the model."""
    def __init__(s, m, k, file, bone=None):
        q = s.q = m.meshes[k]; s.bone = q.v[0][0] if bone is None else bone; B = np.array(detail.pose(m)[s.bone]); s.R, s.o = B[:3, :3], B[:3, 3]; s.P = np.array([np.array(detail.pose(m)[v[0]])[:3] @ [*v[2:5], 1] for v in q.v]); q.v, q.n, q.t, q.f = [], [], [], []; q.file = file

    def add(s, P, N, T, F, both=False):
        """Points, normals and places in the picture; faces turn to their normals."""
        q = s.q; P, N, T = np.asarray(P, float).reshape(-1, 3), unit(np.asarray(N, float).reshape(-1, 3)), np.asarray(T, float).reshape(-1, 2)
        for side in (1, -1)[:1 + both]:
            a = len(q.v); q.v += [(s.bone, 0, *(s.R.T @ (p - s.o))) for p in P]; q.n += [(s.bone, 0, *(s.R.T @ n * side), 0, 0) for n in N]; q.t += [(float(u), float(v)) for u, v in T]
            for i, j, k in F:
                w = np.cross(P[j] - P[i], P[k] - P[i])
                if np.linalg.norm(w) < 1e-6: continue
                f = tuple(a + x for x in ((i, j, k) if w @ (N[i] + N[j] + N[k]) * side > 0 else (i, k, j))); q.f.append((f, f, f, b''))

    def grid(s, P, T, out=None, both=False):
        """A net of rows x columns."""
        P = np.asarray(P, float); h, w = P.shape[:2]; du, dv = np.gradient(P, axis=1), np.gradient(P, axis=0); N = np.cross(du, dv); N = N if out is None else N * np.sign((N * (P - out)).sum(-1, keepdims=True) + 1e-12)
        s.add(P, N, T, [f for y in range(h - 1) for x in range(w - 1) for i in [y * w + x] for f in ((i, i + 1, i + w + 1), (i, i + w + 1, i + w))], both)


def lathe(s, rows, sides, box, c=(0, 0), squash=None):
    """rows of (y, radius) turned round the line of flight; box: its place in the picture (u0, v0, u1, v1)."""
    a = np.linspace(0, 2 * np.pi, sides + 1); y, r = np.array(rows, float).T; A, Y = np.meshgrid(a, y); R = np.repeat(r[:, None], sides + 1, 1) * (1 if squash is None else squash(A)); P = np.stack([c[0] + np.cos(A) * R, Y, c[1] + np.sin(A) * R], -1); g = (y - y.min()) / np.ptp(y); T = np.stack([box[0] + (box[2] - box[0]) * np.repeat(g[:, None], sides + 1, 1), box[1] + (box[3] - box[1]) * np.repeat(np.linspace(0, 1, sides + 1)[None], len(y), 0)], -1); s.grid(P, T, np.stack([np.full_like(A, c[0]), Y, np.full_like(A, c[1])], -1))


def sheets(s, head, tail, half, n, c=(0, 0), turn=0.):
    """Planes of light through the line of flight, each with its own strip of the picture; left in the picture is the tail."""
    for i in range(n):
        a = np.pi * i / n + turn; d = np.array([np.cos(a), 0, np.sin(a)]); m = np.array([c[0], 0, c[1]]); P = [m + d * k * half + [0, y, 0] for y in (tail, head) for k in (-1, 1)]; s.add(P, [np.cross(d, [0, 1, 0])] * 4, [(u, (i + .5 + k * .48) / n) for u in (.004, .996) for k in (-1, 1)], [(0, 1, 3), (0, 3, 2)])          # the game draws light from both sides


def shine(T, tint, core=(1, 1, 1), wide=14, power=2.):
    """White-hot lines with their glow."""
    T = T[..., None]; g = nd.gaussian_filter(T, (wide / 4, wide / 4, 0)) * .9 + nd.gaussian_filter(T, (wide, wide, 0)) * 1.1; return np.clip(T ** power * np.array(core) + (T * .6 + g) * np.array(tint), 0, 1)


def arrow(m, old, name):
    """Shaft, head with four blades, feathers."""
    s = Part(m, 0, 'ownarrow.jpg'); c = (0., (s.P[:, 2].max() + s.P[:, 2].min()) / 2); head, tail = s.P[:, 1].min(), s.P[:, 1].max()
    lathe(s, [(head + 24, 1.0), (head + 30, 1.15), (tail - 3, 1.05), (tail - 1.2, 1.35), (tail, 1.0), (tail + .1, 0)], 8, (0, .02, 1, .24), c)
    lathe(s, [(head, 0), (head + 3, .75), (head + 20, 1.5), (head + 24, 1.9), (head + 27, 1.75), (head + 29, 1.2)], 8, (0, .27, 1, .48), c)
    for i in range(4):                       # the blades of the head, with a ground edge and barbs
        a = np.pi / 4 + np.pi / 2 * i; d, n = np.array([np.cos(a), 0, np.sin(a)]), np.array([-np.sin(a), 0, np.cos(a)]); y = np.array([0, 6, 13, 20, 26, 29.]); w = np.array([.1, 1.9, 3.5, 4.9, 6.0, 4.4]); mid = np.array([c[0], head, c[1]])
        for k in (1, -1): P = np.array([[mid + d * .5 + n * .55 * k + [0, min(v, 24), 0], mid + d * (.5 + (r - .5) * .72) + n * .40 * k + [0, v, 0], mid + d * r + [0, v + (1.5 if j == 4 else 0), 0]] for j, (v, r) in enumerate(zip(y, w))]); s.grid(P, [[(u, .52), (u, .66), (u, .745)] for u in y / 29], P - n * k)
    for i in range(3):                       # the feathers
        a = np.pi / 2 + 2 * np.pi / 3 * i; d = np.array([np.cos(a), 0, np.sin(a)]); y = np.linspace(0, 1, 7); r = np.interp(y, [0, .15, .55, .88, 1], [.2, 2.2, 4.6, 5.4, 3.2]); f = np.array([c[0], tail - 25, c[1]]); P = [[f + d * .9 + [0, 23 * v, 0], f + d * (.9 + q) + [0, 23 * v + 2.5 * q / 5, 0]] for v, q in zip(y, r)]; s.grid(P, [[(v, .985), (v, .985 - .215 * q / 5.4)] for v, q in zip(y, r)], None, True)
    if name != 'Arrow01': return None
    w, h = 512, 256; rg = np.random.default_rng(4); I = np.zeros((h, w, 3)); Y, X = np.mgrid[0:h, 0:w]; v, u = (Y + .5) / h, (X + .5) / w; grain = b.streaks(w, h, rg, 0, 4, 200, .9, 2.2); fine = b.streaks(w, h, rg, 0, 20, 250, .5, 30)
    wood = np.array([.40, .33, .27]) * np.exp(.28 * grain + .10 * fine)[..., None]; round_ = (.45 + .75 * np.sin(np.clip(v / .25, 0, 1) * 2 * np.pi * 1 + .6) ** 2)[..., None]; bind = ((u > .80) & (u < .86) | (u > .17) & (u < .20))[..., None]; thread = np.array([.52, .50, .48]) * (.55 + .45 * np.sin(u * w * .9) ** 2)[..., None]; I = np.where((v < .25)[..., None], np.where(bind, thread, wood) * round_, I)
    steel = np.array([.60, .63, .68]) * (np.exp(.16 * fine + .10 * grain))[..., None]; I = np.where(((v >= .25) & (v < .50))[..., None], steel * (.35 + .9 * np.sin(np.clip((v - .25) / .25, 0, 1) * 4 * np.pi) ** 2)[..., None], I)
    edge = np.clip((v - .655) / .02, 0, 1)[..., None]; I = np.where(((v >= .50) & (v < .76))[..., None], steel * (.62 + .30 * np.sin(u * 3))[..., None] * (1 - edge) + np.array([.95, .97, 1.]) * (1 + .10 * fine[..., None]) * edge, I)
    q = (.985 - v) / .215; barb = np.sin((X - (q * 60)) * .55 + 1.5 * nd.gaussian_filter(rg.standard_normal((h, w)), (10, 10)) * 10); split = nd.gaussian_filter1d(rg.standard_normal(w), 1.2)[np.clip((X - q * 60).astype(int), 0, w - 1)]; white = np.array([.86, .87, .90]) * (.80 + .10 * barb - .22 * np.clip(split, .3, 1))[..., None]; white = np.where((q < .07)[..., None], [.55, .5, .45], white); white = white * (1 - .45 * np.clip((q - .62) / .1, 0, 1) * (q < .86))[..., None]; return np.where((v >= .76)[..., None], white, I)


def thunder(m, old, name):
    s = Part(m, 0, 'ownarrow4.jpg'); P = s.P; head, tail = P[:, 1].min() - 5, P[:, 1].max(); c = (P[:, 0].mean(), P[:, 2].mean()); sheets(s, head, tail, 22, 3, c); rg = np.random.default_rng(14); h, w = 128, 512; rows = []
    for i in range(3):
        x = np.array([6, 90, 190, 262, 340, 410, 470, 505]); y = h / 2 + np.array([0, .10, -.14, .22, -.26, .24, -.12, .0]) * h * (1, -1, .8)[i] + rg.normal(0, 4, 8); lines = []
        for k, wd, l in ((0, 7., 1.), (1, 3., .7), (2, 2.4, .55)):
            z = y + (rg.normal(0, 9, 8) if k else 0); z[0], z[-1] = h / 2, h / 2; pts = [b.bolt((z[j], x[j]), (z[j + 1], x[j + 1]), rg, .11, 3) for j in range(7)]; lines += [(p, wd * (.35 + .65 * (j + 1) / 7), l) for j, p in enumerate(pts)]
            if k == 0: main = np.concatenate(pts)
        for _ in range(15): q = main[rg.integers(8, len(main) - 4)]; e = q + [rg.choice([-1, 1]) * rg.uniform(12, 34), -rg.uniform(15, 50)]; e[0] = np.clip(e[0], 8, h - 8); lines.append((b.bolt(q, e, rg, .2, 3), 1.8, .6))
        rows.append(shine(b.trace((h, w), lines), (1., .52, .06), (1, .97, .72), 13))
    I = np.concatenate(rows); return b.same(I * fade(I, 3), old)


def fade(I, n):
    """Nothing is cut off at the rims of the strips."""
    h, w = I.shape[:2]; k = h // n; y = np.arange(h) % k; x = np.arange(w); return (np.clip(np.minimum(y, k - 1 - y) / (k * .12), 0, 1) * np.ones((w, 1))).T[..., None] * np.clip(np.minimum(x, w - 1 - x) / 10, 0, 1)[None, :, None]


def laser(m, old, name):
    s = Part(m, 0, 'ownarrow3.jpg'); P = s.P; head, tail = P[:, 1].min() - 4, P[:, 1].max() + 6; sheets(s, head, tail, 8.6, 3, (P[:, 0].mean(), P[:, 2].mean())); rg = np.random.default_rng(15); h, w = 128, 512; rows = []
    for i in range(3):
        x = np.linspace(4, w - 6, 160); u = x / w; lines = []; env = np.clip((1 - u) / .10, 0, 1) ** .7 * np.clip(u / .5, 0, 1)
        for k in range(5): z = h / 2 + np.sin(x / w * (10 + 3 * k) + rg.uniform(0, 6)) * (3 + 4.2 * k) * np.clip((1 - u) / .25, 0, 1) * (.4 + .6 * u); lines += [(list(zip(z[j:j + 9], x[j:j + 9])), 1.7, .55 * env[j + 4] + .08) for j in range(0, 152, 8)]
        lines += [([(h / 2, x[j]), (h / 2, x[min(159, j + 9)])], 1.5 + 8 * env[j + 4], .25 + .75 * env[j + 4]) for j in range(0, 152, 8)]
        rows.append(shine(b.trace((h, w), lines), (.30, .95, .02), (1, 1, .55), 15))
    I = np.concatenate(rows); return b.same(I * fade(I, 3), old)


def blade(m, old, name):
    """A bent blade of light: bright at its front edge, thinner behind."""
    s = Part(m, 0, 'ownarrow2.jpg'); ctl = np.array([(-22.7, 38.2), (-16.5, 20), (-10.5, 4), (-3.6, -5.6), (3.5, -6.6), (13, -2.2), (25.5, 7.5)]); k = np.linspace(0, 6, 31); F = np.stack([nd.map_coordinates(ctl[:, i], [k], order=2, mode='nearest') for i in range(2)], -1); t = k / 6; deep = 13.5 * np.sin(np.pi * np.clip(t, 0, 1)) ** .8; G = unit(np.gradient(F, axis=0)); N = np.stack([-G[:, 1], G[:, 0]], -1); I = F + N * deep[:, None]; rows = np.array([0, .18, .45, .75, 1.]); z = np.array([0, 2.4, 3.1, 2.0, 0]) * (deep.max() and 1)
    for side in (1, -1): P = np.stack([np.concatenate([F * (1 - r) + I * r, (side * zz * np.sin(np.pi * t) ** .6)[:, None]], 1) for r, zz in zip(rows, z)]); s.grid(P, [[(u, v) for u in t] for v in rows], P - [0, 0, side * 5.])
    w, h = 512, 128; rg = np.random.default_rng(16); v, u = np.mgrid[0:h, 0:w]; v, u = v / h, u / w; w1 = b.streaks(w, h, rg, .9, 6, 120, .9, 4); L = np.exp(-(v / .05) ** 2) + .75 * np.exp(-v / .30) * np.exp(.45 * w1) + .35 * np.exp(-((v - .45 - .03 * np.sin(u * 9)) / .02) ** 2); L *= np.clip(np.minimum(u, 1 - u) / .06, 0, 1) * np.clip((1 - v) / .2, 0, 1)
    I = np.clip(L[..., None] * np.array([.05, .80, .55]) + np.clip(L - .8, 0, 1)[..., None] * np.array([.7, .6, .6]), 0, 1); return b.same(I, old * .8)


def saw(m, old, name):
    """A round saw: teeth with a ground edge that glows, a raised middle with a hole."""
    s = Part(m, 0, 'ownsaw.jpg'); P = s.P; c = (P.max(0) + P.min(0)) / 2; e = np.ptp(P, axis=0); flat = int(e.argmin()); ax = [i for i in range(3) if i != flat]; R = e[ax].max() / 2; n = 10; per = 5; A = np.linspace(0, 2 * np.pi, n * per + 1); f = (A * n / (2 * np.pi)) % 1; f[-1] = 0; tip = .69 + .31 * np.where(f < .78, (f / .78) ** 1.4, (1 - f) / .22); lean = np.where(f < .78, f / .78, 1) * .16; thick = e[flat] / 2
    rings = [(.17, 1.9), (.20, 2.4), (.34, 2.4), (.40, 1.15), (.68, .8)]; D = lambda r, a, z: np.stack([(np.cos(a) * r * R + c[ax[0]]), (np.sin(a) * r * R + c[ax[1]]), np.broadcast_to(z + c[flat], a.shape)], -1)
    def place(Q): W = np.zeros_like(Q); W[..., ax[0]], W[..., ax[1]], W[..., flat] = Q[..., 0], Q[..., 1], Q[..., 2]; return W
    T = lambda r, a: np.stack([.5 + .49 * np.cos(a) * r, .5 + .49 * np.sin(a) * r], -1); up = np.zeros(3); up[flat] = 1
    for k in (1, -1):
        rs = [(np.full_like(A, r), A, k * z * thick) for r, z in rings] + [(.69 + (tip - .69) * .72, A + lean * .8, k * .60 * thick), (tip, A + lean, k * .04 * thick)]; G = np.stack([place(D(*x)) for x in rs]); s.grid(G, np.stack([T(x[0], x[1]) for x in rs]), G - up * k * 50)
    G = np.stack([place(D(np.full_like(A, .17), A, k * 1.9 * thick)) for k in (1, -1)]); s.grid(G, np.stack([T(np.full_like(A, r), A) for r in (.17, .22)]), 2 * G - place(D(np.zeros_like(A), A, 0))[None])
    n_ = 256; rg = np.random.default_rng(17); y, x = (np.mgrid[0:n_, 0:n_] + .5) / n_ * 2 - 1; r = np.hypot(x, y) / .98; a = np.arctan2(y, x); ring = nd.gaussian_filter1d(rg.standard_normal(1024), 1.1)[np.clip((r * 700).astype(int), 0, 1023)]; spot = np.cos(a * 2 + r * 2.) ** 2; L = .40 + .10 * ring + .30 * spot ** 3 + .05 * nd.gaussian_filter(rg.standard_normal((n_, n_)), 2) * 4
    for q, d in ((.34, .5), (.40, .55), (.655, .35)): L *= 1 - d * np.exp(-((r - q) / .014) ** 2)
    holes = np.min([np.hypot(x / .98 - .53 * np.cos(t), y / .98 - .53 * np.sin(t)) for t in np.arange(6) * np.pi / 3 + .3], 0); L = np.where(holes < .05, .05, L * (1 + .5 * np.exp(-((holes - .065) / .014) ** 2))); g = np.clip((r - .665) / .05, 0, 1); I = L[..., None] * np.array([.96, .95, 1.]); hot = np.stack([.05 + .45 * np.clip((r - .90) / .1, 0, 1), .84 + .16 * np.clip((r - .68) / .3, 0, 1), .86 + .14 * np.clip((r - .68) / .3, 0, 1)], -1) * (.92 + .12 * np.clip(ring, -1, 1))[..., None]; return np.clip(I * (1 - g[..., None]) + hot * g[..., None], 0, 1)


def nature(m, old, name):
    """A vine wound round the line of flight, with leaves, and a head of petals."""
    s, k = Part(m, 0, 'ownpetal.jpg'), Part(m, 1, 'ownvine.jpg'); V, F = k.P, s.P; c = np.array([np.median(V[:, 0]), np.median(V[:, 2])]); c = np.array([(V[:, 0].max() + V[:, 0].min()) / 2, (V[:, 2].max() + V[:, 2].min()) / 2]); y0, y1 = V[:, 1].min(), V[:, 1].max(); front = F[:, 1].mean() < V[:, 1].mean(); R = 9.
    t = np.linspace(0, 1, 110); a = t * 2 * np.pi * 6; r = R * (.55 + .45 * np.sin(np.pi * np.clip(t * 1.1, 0, 1))); C = np.stack([c[0] + np.cos(a) * r, y0 + (y1 - y0) * t, c[1] + np.sin(a) * r], -1); d = unit(np.gradient(C, axis=0)); u = unit(C - np.stack([np.full_like(t, c[0]), C[:, 1], np.full_like(t, c[1])], -1)); u = unit(u - d * (u * d).sum(-1, keepdims=True)); v = np.cross(d, u); th = (1.5 - .9 * np.abs(t - (.15 if front else .85)))[:, None]; G = np.stack([C + (u * np.cos(q) + v * np.sin(q)) * th for q in np.linspace(0, 2 * np.pi, 7)], 1); k.grid(G, [[(g * 6 % 1 * .0 + g, j / 6 * .48 + .01) for j in range(7)] for g in t], C[:, None])
    for i in range(14):                      # leaves
        j = 6 + i * 7; o, w, l = C[j], unit(u[j] * .8 + d[j] * (.9 if front else -.9)), v[j]; L = 7.5; x = np.linspace(0, 1, 5); wd = np.array([.1, 1.9, 2.5, 1.5, .05]); P = np.array([[o + w * L * q + l * e * h_ + u[j] * (abs(e) * .5 - 1.2 * q * q) for e in (-1, 0, 1)] for q, h_ in zip(x, wd)]); k.grid(P, [[(q, .76 + e * .235 * h_ / 2.5) for e in (-1, 0, 1)] for q, h_ in zip(x, wd)])
    head, back = F[:, 1].min(), F[:, 1].max(); c2 = np.array([(F[:, 0].max() + F[:, 0].min()) / 2, (F[:, 2].max() + F[:, 2].min()) / 2]); axis = -1 if front else 1; y_tip, y_root = (head, back) if front else (head, back)
    for ring in range(3):
        for i in range(3):
            a = 2 * np.pi * (i / 3 + ring / 6) ; e = np.array([np.cos(a), 0, np.sin(a)]); n = np.array([-np.sin(a), 0, np.cos(a)]); x = np.linspace(0, 1, 6); out = np.interp(x, [0, .35, .7, 1], [1., 5.5, 5.0, .6]) * (1 - .18 * ring); wd = np.interp(x, [0, .3, .65, 1], [1., 4.6, 3.9, .1]); root = y_root - (y_root - y_tip) * .24 * (2 - ring); L = (y_root - y_tip) * .52; P = np.array([[np.array([c2[0], root - L * q, c2[1]]) + e * o * (1 - .22 * g * g) + n * g * h_ for g in (-1, -.5, 0, .5, 1)] for q, o, h_ in zip(x, out, wd)]); s.grid(P, [[((ring + .5 + .46 * g * h_ / 4.6) / 3, .02 + .96 * q) for g in (-1, -.5, 0, .5, 1)] for q, h_ in zip(x, wd)])
    w, h = 192, 128; rg = np.random.default_rng(18); y, x = np.mgrid[0:h, 0:w]; col = np.array([(.80, .62, 1.), (1., .90, .36), (1., .66, .66)]); i = np.minimum(2, x * 3 // w); g = (x / w * 3 - i - .5) / .46; q = y / h; vein = np.exp(-(np.sin(g * 9 * (1.15 - .5 * q)) / .22) ** 2); L = (.35 + .65 * q) * (1 - .35 * np.abs(g) ** 2) * (1 - .30 * vein) + .35 * np.exp(-((np.abs(g) - np.interp(q, [0, .3, .65, 1], [.2, .98, .83, .05])) / .07) ** 2); petal = np.clip(L[..., None] * col[i], 0, 1)
    w, h = 512, 128; y, x = np.mgrid[0:h, 0:w]; f = b.streaks(w, h, rg, 0, 4, 120, .9, 3); v = y / h; L = np.where(v < .5, .40 + .45 * np.sin(v * 2 * np.pi) ** 2 + .12 * f, 0); e = (v - .76) / .235; side = np.exp(-(np.sin((x / w * 9 - np.abs(e) * 1.6) * np.pi) / .2) ** 2) * (np.abs(e) > .05); L = np.where(v >= .5, .42 + .28 * side + .6 * np.exp(-(e / .05) ** 2) + .25 * np.abs(e), L); vine = np.clip(L[..., None] * np.array([.66, .78, .32]), 0, 1); return {'ownpetal': b.same(petal, old['Bowtt2'] * .9), 'ownvine': b.same(vine, old['Bowtt'])}


def wing(m, old, name):
    """Nine feathers with a quill and barbs where the old picture has soft stripes; the shape and the beat of the wings stay."""
    m.meshes[0].file = 'ownwing.jpg'; n = 256; k = n / 32; rg = np.random.default_rng(19); root = np.array([26.5, .8]); tips = [(2.5, 5.5), (3.5, 9.4), (2.2, 12.5), (2., 15.5), (3.2, 18.6), (1.6, 22.4), (2., 27.6), (7.3, 28.), (12.5, 24.5)]
    Y, X = np.mgrid[0:n, 0:n] + .5; T = np.zeros((n, n))
    for j in (0, 8, 1, 2, 7, 3, 4, 6, 5):        # the middle ones lie on top
        t = np.array(tips[j]); o = root + (np.array([24.2, 7.5]) - root) * (j / 8) ** 1.3; c = (o + t) / 2 + np.array([1.9, .9]) * (.3 + j / 8); u = np.linspace(0, 1, 160)[:, None]; C = (o * (1 - u) ** 2 + 2 * c * u * (1 - u) + t * u * u) * k; d = np.gradient(C, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True); long = np.linalg.norm(np.diff(C, axis=0), axis=1).sum()
        D = (Y[..., None] - C[:, 0]) ** 2 + (X[..., None] - C[:, 1]) ** 2; i = D.argmin(-1); r = np.sqrt(D.min(-1)); side = np.sign((X - C[i, 1]) * d[i, 0] - (Y - C[i, 0]) * d[i, 1]); v = i / 159; past = ((Y - C[-1, 0]) * d[-1, 0] + (X - C[-1, 1]) * d[-1, 1]); along = v * long - r * 1.1          # barbs lean towards the tip
        noise = nd.gaussian_filter1d(rg.standard_normal((2, 400)), (.9), axis=1); noise /= noise.std(); fine = np.where(side > 0, np.interp(along, np.arange(400) - 60, noise[0]), np.interp(along, np.arange(400) - 60, noise[1])); cut = nd.gaussian_filter1d(rg.uniform(0, 1, 400), 2.2); cut = (cut - cut.min()) / np.ptp(cut); wide = np.where(side > 0, 12.5, 9.) * np.sin(np.pi * np.clip(v * .96 + .02, 0, 1) ** .9) ** .6 * (.72 + .40 * np.interp(along + side * 7, np.arange(400) - 60, cut))
        m_ = np.clip((wide - r) / 2.2, 0, 1) * (past < 1.5); L = (.36 + .22 * (1 - r / np.maximum(wide, 1)) + .15 * fine) * (1.15 - .45 * v) + .75 * np.exp(-(r / (.5 + 1.1 * (1 - v))) ** 2) * np.clip((1 - v) / .1, 0, 1); shadow = np.clip((wide + 5 - r) / 5, 0, 1) * (past < 3); T = T * (1 - .45 * shadow) * (1 - m_) + np.clip(L, 0, 1.2) * m_
    glow = nd.gaussian_filter(T, 5); tint = np.stack([b.up(nd.gaussian_filter(old[..., i], 1.3), n) for i in range(3)], -1); near = b.up(nd.gaussian_filter(b.light(old), 1.3), n); tint = (tint + .02 * np.array([.5, 1, 1])) / (near[..., None] + .02); return {'ownwing': b.same(np.clip(T[..., None] * tint * (.45 + 1.5 * near[..., None]) + np.clip(T - .75, 0, 1)[..., None] * .5 + .25 * glow[..., None] * tint * near[..., None], 0, 1), old)}


def double(m, old, name):
    """The violet crystal: light runs along its edges, fine grooves inside."""
    m.meshes[0].file = 'owncrystal.jpg'; n = 256; rg = np.random.default_rng(20); base = np.stack([b.up(old[..., i], n) for i in range(3)], -1); g = b.streaks(n, n, rg, np.pi / 2, 3, 120, 1.0, 3); f = b.streaks(n, n, rg, np.pi / 2 - .5, 2, 40, 1.2, 3); x = np.arange(n) / n; rim = np.exp(-(x / .035) ** 2) + .35 * np.exp(-((x - .33 - .02 * g) / .012) ** 2)
    return {'owncrystal': b.same(np.clip(base * np.exp(.30 * g + .45 * np.clip(f, -1, 1.2))[..., None] + rim[..., None] * np.array([.85, .70, 1.]), 0, 1), old)}


def bomb(m, old, name):
    """Five turning rings of red sparks around a burning crescent: every spark is a thin curved line with a hot head."""
    m.meshes[0].file = 'ownsparks.jpg'; n = 256; rg = np.random.default_rng(23); L = []; hot = []
    for i in range(150):
        t = rg.uniform(0, 2 * np.pi); r = rg.uniform(.315, .455) * n; far = rg.uniform(.10, .34); lean = rg.uniform(-.055, -.005) * n; a = t + np.linspace(0, far, 12); q = r + lean * np.linspace(-1, 1, 12); P = np.stack([n / 2 - q * np.sin(a), n / 2 + q * np.cos(a)], 1); l = rg.uniform(.45, 1)
        for k in range(0, 11, 2): L.append((P[k:k + 3], .9 + .9 * k / 11, l * (.25 + .75 * k / 11)))
        hot.append((P[10:], 1.2, l))
    T, H = b.trace((n, n), L), b.trace((n, n), hot); base = np.stack([b.up(nd.gaussian_filter(old[..., i], .5), n) for i in range(3)], -1); y, x = np.mgrid[0:n, 0:n] + .5; d = np.hypot(x - n / 2, y - n / 2) / n; crescent = base * np.clip((.285 - d) / .02, 0, 1)[..., None]; a = np.arctan2(n / 2 - y, x - n / 2)
    g = nd.gaussian_filter1d(rg.standard_normal(900), 1.1); g /= g.std(); thread = np.exp(.5 * np.interp(d * 1500 + 30 * a, np.arange(900), g)); glow = nd.gaussian_filter(T, 4)
    return {'ownsparks': b.same(np.clip(T[..., None] * np.array([1., .10, .03]) + H[..., None] * np.array([.5, .55, .22]) + glow[..., None] * np.array([.35, .02, .0]) + crescent * thread[..., None] * 1.15, 0, 1) * b.edge(n)[..., None], old)}


TABLE = {'Arrow01': (arrow, 'Bow_b', 'ownarrow'), 'Arrowsteel01': (arrow, None, None), 'Arrowthunder01': (thunder, 'Bow_d', 'ownarrow4'), 'Arrowlaser01': (laser, 'Bow_c', 'ownarrow3'), 'Arrowv01': (blade, 'V', 'ownarrow2'), 'Arrowsaw01': (saw, 'Toothed_whee', 'ownsaw'), 'Arrownature01': (nature, ('Bowtt', 'Bowtt2'), None), 'Arrowwing01': (wing, 'Bu009', None), 'Arrowdouble01': (double, 'Crossb', None), 'Arrowbomb01': (bomb, '../../../item/05-staffs/006/wwe', None)}


def make(content, out, name):
    f, was, new = TABLE[name]; src = os.path.join(content, MODELS, name); d = os.path.join(out, MODELS, name); os.makedirs(d, exist_ok=True); m = bmd.load(os.path.join(src, name + '.bmd')); read = lambda k: np.asarray(mufiles.read(next(p for p in (os.path.join(src, k + e) for e in ('.ozj', '.OZJ')) if os.path.exists(p))).convert('RGB'), float) / 255; old = {k: read(k) for k in was} if isinstance(was, tuple) else read(was) if was else None
    r = f(m, old, name); bmd.save(m, os.path.join(d, name + '.bmd'))
    for k, I in (r if isinstance(r, dict) else {new: r} if r is not None else {}).items(): mufiles.write(Image.fromarray(np.uint8(np.clip(I, 0, 1) * 255 + .5)), os.path.join(d, k + '.ozj')); print(' ', k, I.shape[:2], I.mean().round(3))
    print(name, [len(q.f) for q in m.meshes])


if __name__ == '__main__':
    for name in sys.argv[3:] or TABLE: make(*sys.argv[1:3], name)
