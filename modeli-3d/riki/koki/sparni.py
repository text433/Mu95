"""sparni.py <Content> <out Content> [001 002]: the wings a hero wears (item/12-wings), built anew on the picture of the old ones.

A wing was a flat sheet of sixteen faces with a picture of 128 x 128 on it.  001 Wings of Heaven is now made of feathers: long ones at the tip, rows of shorter
ones that lie over each other like shingles on both sides, a tail at the body, a rounded arm in front.  002 Wings of Satan has bones as round tubes with claws
and a skin that billows between them.  Everything is laid out on the old picture (u, v) and lifted from there onto the old sheet, so size, place and outline stay.
The bones of a wing turn about upright lines, so a point belongs to the bone in whose strip it lies, as in the old sheet, and the wing bends where it used to.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image, ImageFilter
import bmd, detail, mufiles, kalums
from zobeni import put, unit
ITEM = 'item/12-wings'


def plate(x, y, soft=2e-5):
    """A thin plate through the points: places in the picture -> points in space, smooth in between."""
    kern = lambda a: (lambda r2: np.where(r2 > 0, r2 * np.log(np.maximum(r2, 1e-20)) / 2, 0))(((a[:, None] - x[None]) ** 2).sum(2)); n = len(x); L = np.c_[np.ones(n), x]; A = np.block([[kern(x) + soft * np.eye(n), L], [L.T, np.zeros((3, 3))]]); w = np.linalg.solve(A, np.r_[y, np.zeros((3, y.shape[1]))])
    return lambda a: kern(a) @ w[:n] + np.c_[np.ones(len(a)), a] @ w[n:]


class Sheet:
    """One old wing as a smooth surface: a place in the picture -> a point, the way the sheet faces there and its bone."""
    def __init__(self, q, B, side, cuts):
        P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); at = {}
        for f in q.f:
            if P[list(f[0][:3]), 0].mean() * side > 0:
                for i, t in zip(f[0][:3], f[2][:3]): at[i] = q.t[t][:2]
        k = list(at); self.f = plate(np.array([at[i] for i in k]), P[k]); self.side, self.cuts = side, cuts
        names = sorted({(round(abs(P[i, 0])), q.v[i][0]) for i in k}); self.bones = [b for b in dict.fromkeys(b for _, b in names)]; self.bones.sort()

    def __call__(self, uv): return self.f(np.asarray(uv, float).reshape(-1, 2))

    def normal(self, uv, e=.02):
        uv = np.asarray(uv, float).reshape(-1, 2); n = unit(np.cross(self(uv + [e, 0]) - self(uv - [e, 0]), self(uv + [0, e]) - self(uv - [0, e]))); return n * np.sign(n[:, 1:2] + 1e-9)      # towards the back

    def bone(self, P): return np.array(self.bones)[np.searchsorted(self.cuts, np.abs(P[:, 0]))]


def spline(pts, n=None, at=None):
    """A smooth line through the points; `at` runs from 0 to 1 along it."""
    p = np.asarray(pts, float); l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p[:, :2], axis=0), axis=1))]; l /= l[-1]; m = np.gradient(p, l, axis=0); one = at is not None and np.ndim(at) == 0; a = np.atleast_1d(np.linspace(0, 1, n) if at is None else at).clip(0, 1); i = np.searchsorted(l, a, 'right').clip(1, len(l) - 1) - 1
    h = (l[i + 1] - l[i])[:, None]; t = (a - l[i])[:, None] / h; r = (2 * t ** 3 - 3 * t ** 2 + 1) * p[i] + (t ** 3 - 2 * t ** 2 + t) * h * m[i] + (3 * t ** 2 - 2 * t ** 3) * p[i + 1] + (t ** 3 - t ** 2) * h * m[i + 1]; return r[0] if one else r


def face(q, B, sheet, P, U, F, crease, back, N=None, own=.55):
    """Faces turned to the back (or to the front) of the hero.  The light falls as on the old sheet, which looked to the front; `own` is how much of the tilt of
    the new faces shows in it."""
    F = np.asarray(F); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])[:, 1]; F = np.where(((g > 0) == back)[:, None], F, F[:, ::-1]); first = len(q.v); bones = sheet.bone(P); put(q, B, bones, P, U, F, crease)
    if N is not None: soften(q, B, first, P, N, own)


def soften(q, B, first, P, N, own):
    for i in range(first, len(q.v)):
        b, _, *v = q.v[i]; R, o = B[b][:3, :3], B[b][:3, 3]; n = R @ q.n[i][2:5]; k = np.abs(P - (R @ v + o)).sum(1).argmin(); n = n if n @ N[k] < 0 else -n; n = unit((n * own - N[k] * (1 - own))[None])[0]; q.n[i] = (b, 0, *(R.T @ n), *q.n[i][5:])


# ---- feathers -------------------------------------------------------------------------------------------------------------------------------------------
KINDS = 8; WIDE, TALL = 512, 256                                                                                          # columns of the picture: 3 long, 3 middle, 2 small


def plumage(mean):
    """The picture with eight feathers side by side, quill below, tip above; grey like the old wing."""
    k = 2; W, H = WIDE * k, TALL * k; w = W // KINDS; out = np.zeros((H, W, 4)); rng = np.random.default_rng(7)
    for c in range(KINDS):
        s = 1 - (np.arange(H)[:, None] + .5) / H; x = (np.arange(w)[None] + .5) / w * 2 - 1; s, x = np.broadcast_arrays(s, x); kind = 0 if c < 3 else 1 if c < 6 else 2; lean = (.34, .1, 0)[kind] * (-1 if c % 2 else 1); long = (9., 5., 3.)[kind]
        mid = lean * .5 * (s - .15) ** 2 * (1 if kind else 1.2); y = x - mid; tip = (.80, .78, .66)[kind]; wide = np.where(s < tip, np.minimum(1, (s / .16).clip(0) ** .6), np.sqrt((1 - ((s - tip) / (.985 - tip)).clip(0, 1) ** (2.2, 2.4, 2.)[kind]).clip(0))) * (.80, .84, .9)[kind]
        if kind == 0: wide = wide * np.where(y * lean < 0, 1 - .28 * s, 1)
        barb = s * long + .55 - np.abs(y) * (.95, .8, .62)[kind]; row = barb * (26, 24, 20)[kind]; n = np.floor(row).astype(int) % 997; table = rng.random(997); each = table[n]
        cut = np.zeros_like(s)
        for side in (-1, 1):                                                                                             # the vane is torn here and there, along its barbs
            for g in rng.uniform(.25, .93, (4, 3, 2)[kind]): at = g * long + .1; d = (barb - at) / (.035 + .05 * np.abs(y)); cut = np.maximum(cut, np.where(y * side > .32 + .3 * rng.random(), np.exp(-d ** 2 * 2.5), 0))
        edge = (wide - np.abs(y) - .05 * (each - .5) * (s < .97) - cut * .5) * w / 2; down = np.where(s < .2, (each > .45) * .5 + .5, 1.)
        a = np.clip(edge / 1.6 + .5, 0, 1) * down; quill = np.clip((.045 * (1.15 - s) + .012 - np.abs(y)) * w / 2 + .5, 0, 1) * (s < .96); a = np.maximum(a, quill)
        line = .5 + .5 * np.cos(2 * np.pi * row); v = .80 + .12 * s + .05 * (each - .5) * 2 - .085 * (1 - line); v -= .22 * np.clip(1 - s / .32, 0, 1) ** 1.3; v -= .16 * np.clip(np.abs(y) / np.maximum(wide, .05), 0, 1) ** 4; v -= .11 * np.exp(-((y - .07) / .06) ** 2); v += .05 * np.sin(s * 9 + c) * .6
        v = v * (1 - quill) + (.97 - .12 * (y > .008)) * quill; v *= (1, .95, .9, 1, .94, .88, .98, .9)[c]; out[:, c * w:(c + 1) * w, :3] = v[..., None]; out[:, c * w:(c + 1) * w, 3] = a
    solid = out[..., 3] > .5; C = out[..., :3]; C *= mean / 255 / C[solid].mean(); im = Image.fromarray((np.concatenate([C.clip(0, 1), out[..., 3:]], 2) * 255).round().astype('uint8'), 'RGBA'); return im.resize((WIDE, TALL), Image.LANCZOS)


def feather(q, B, sheet, root, tip, width, kind, lift=(0, 0), bow=.06, seg=6, across=2, twist=.5, back=True, fold=.5):
    """A strip from the root to the tip (places in the picture); `lift` is how far it lies off the sheet at either end."""
    root, tip = np.asarray(root, float), np.asarray(tip, float); d = tip - root; side = np.array([-d[1], d[0]]); s = np.linspace(0, 1, seg + 1); line = root + d * s[:, None] + side * (bow * (np.sin(np.pi * s) * .6 - s ** 2 * .9))[:, None]
    t = np.gradient(line, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]; r = np.stack([-t[:, 1], t[:, 0]], 1); x = np.linspace(-1, 1, across + 1); uv = (line[:, None] + r[:, None] * (x[None, :, None] * width / 2)).reshape(-1, 2); C, N = np.repeat(sheet(line), across + 1, 0), np.repeat(sheet.normal(line), across + 1, 0)
    P = sheet(uv); X, S = np.tile(x, seg + 1), np.repeat(s, across + 1); off = lift[0] + (lift[1] - lift[0]) * S + twist * X * (.3 + .7 * S) * sheet.side + fold * (1 - np.abs(X)) * (1 if back else -1); P = P + N * off[:, None]
    col = (kind + .5 + X * .485) / KINDS; U = np.stack([col, 1 - S * .985 - .006], 1); w = across + 1; F = [f for i in range(seg) for j in range(across) for a in [i * w + j] for f in ((a, a + 1, a + w + 1), (a, a + w + 1, a + w))]; face(q, B, sheet, P, U, F, .2, back, N)


def heaven(q, B, sheet):
    px = lambda p: np.asarray(p, float) / 900; rng = np.random.default_rng(3)
    arm = px([(25, 560), (30, 470), (60, 415), (150, 378), (240, 300), (320, 205), (390, 165), (470, 150), (545, 158)])      # from the body to the wrist, a little inside the edge
    root = px([(560, 200), (540, 215), (500, 235), (440, 262), (370, 300), (300, 345), (220, 398), (150, 440), (100, 480), (75, 520), (62, 570)]); ends = px([(880, 22), (885, 120), (842, 205), (795, 290), (725, 352), (630, 420), (530, 492), (420, 560), (330, 610), (245, 640), (180, 660)])
    tail0 = px([(100, 520), (82, 528), (64, 536), (48, 540), (36, 540)]); tail1 = px([(262, 720), (318, 800), (255, 866), (165, 862), (88, 800)])
    def row(a, b, n, width, kinds, lift, **kw):
        for i, s in enumerate((np.arange(n) + .5) / n):
            j = rng.normal(0, 1, 3); A, Z = spline(a, at=s), spline(b, at=s + j[0] * .12 / n); Z = A + (Z - A) * (1 + .035 * j[1]); feather(q, B, sheet, A, Z, width * (1 + .06 * j[2]), kinds[i % len(kinds)], lift, **kw)
    row(root, ends, 27, .052, (0, 1, 2, 0, 2, 1), (.1, .1), bow=-.10, seg=6, twist=.9)                                       # flight feathers
    row(tail0, tail1, 9, .055, (4, 1, 5, 2), (.2, .9), bow=-.12, seg=5, twist=.8)                                                       # the tail at the body
    arm2 = spline(arm, at=np.linspace(.06, 1, 11)); way = lambda f: root * (1 - f) + ends * f
    lead = arm2[::-1]
    for back in (True, False):
        o = 1 if back else -1
        row(lead * .35 + root * .65, way(.50), 24, .050, (3, 4, 5), (1.7 * o, .55 * o), bow=-.08, seg=4, twist=.7, back=back)
        row(lead * .7 + root * .3, way(.27), 24, .046, (4, 3, 5), (2.5 * o, 1.3 * o), bow=-.06, seg=3, twist=.6, back=back)
        row(lead * .93 + root * .07, way(.09), 25, .042, (6, 7), (3.0 * o, 2.1 * o), bow=-.04, seg=2, twist=.5, back=back)
        row(lead * 1.02 - root * .02, lead * .45 + root * .55, 26, .040, (7, 6), (2.6 * o, 3.0 * o), bow=-.03, seg=2, twist=.4, back=back)
    for a, b in (((455, 165), (512, 72)), ((470, 168), (545, 110)), ((440, 172), (478, 104))): feather(q, B, sheet, px(a), px(b), .05, 6, (1, 1.5), bow=.1, seg=3)              # the tuft at the wrist
    line = spline(arm, 17); s = np.linspace(0, 1, 17); C, N = sheet(line), sheet.normal(line); t = unit(np.gradient(C, axis=0)); out = np.cross(t, N); r = np.interp(s, [0, .12, .5, .9, 1], [2.2, 3.4, 3.2, 2.4, .6]); k = 7
    P = np.concatenate([C[:, None] + r[:, None, None] * (np.cos(a) * out + np.sin(a) * N)[:, None] for a in np.arange(k + 1) / k * 2 * np.pi], 1).reshape(-1, 3); U = np.stack([(3.5 + .25 * np.cos(np.tile(np.arange(k + 1) / k * 2 * np.pi, 17))) / KINDS, .25 + .5 * (np.repeat(s, k + 1) * 3 % 1)], 1)
    U[:, 1] = .3 + .35 * np.abs(np.repeat(s, k + 1) * 6 % 2 - 1); F = np.array([f for i in range(16) for j in range(k) for a in [i * (k + 1) + j] for f in ((a, a + 1, a + k + 2), (a, a + k + 2, a + k + 1))]); mid = np.repeat(C, k + 1, 0); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); F = np.where((np.einsum('ij,ij->i', g, P[F[:, 0]] - mid[F[:, 0]] + P[F[:, 2]] - mid[F[:, 2]]) > 0)[:, None], F, F[:, ::-1]); first = len(q.v); put(q, B, sheet.bone(P), P, U, F, .3); soften(q, B, first, P, np.repeat(N, k + 1, 0), .5)


# ---- skin and bones -------------------------------------------------------------------------------------------------------------------------------------
# lines on the old picture (900 x 900) with the thickness of the bone along them
BONES = {'arm': ([(28, 445), (70, 418), (130, 385), (205, 318), (280, 225), (330, 160), (368, 112)], [4.6, 4.2, 3.6, 3.3, 3.4, 4.2]), 'lead': ([(355, 112), (390, 92), (450, 92), (560, 112), (680, 108), (790, 106), (872, 126)], [4.4, 3.6, 2.7, 2.3, 2., 1.5, .25]),
         'two': ([(372, 118), (450, 196), (540, 286), (620, 385), (688, 480), (732, 572)], [3.6, 2.5, 2., 1.8, 1.7, 1.3, .2]), 'three': ([(372, 124), (420, 235), (480, 355), (520, 470), (542, 570), (563, 682)], [3.2, 2.2, 1.8, 1.7, 1.6, 1.3, .2]),
         'four': ([(366, 126), (377, 250), (370, 400), (345, 560), (312, 700), (284, 872)], [3.4, 2.4, 2., 1.8, 1.8, 1.4, .2]), 'body': ([(28, 452), (26, 600), (21, 740), (17, 886)], [3.4, 2.2, 1.7, 1.5, .2]), 'claw': ([(366, 130), (352, 92), (338, 50), (311, 6)], [4., 3.6, 2.4, .2])}


def satan(q, B, sheet, n=30):
    lines = {k: spline(np.array(p) / 900, 40) for k, (p, r) in BONES.items()}; uv = np.stack(np.meshgrid(np.linspace(.003, .997, n + 1), np.linspace(.003, .997, n + 1)), 2).reshape(-1, 2); alpha = np.asarray(sheet.im)[..., 3]; h = len(alpha)
    dist = np.min([np.linalg.norm(uv[:, None] - l[None], axis=2).min(1) for k, l in lines.items() if k != 'claw'], 0) * 900; N = sheet.normal(uv); P = sheet(uv) + N * (6.5 * (1 - np.exp(-(dist / 62) ** 2)) - .6)[:, None]
    grow = np.asarray(Image.fromarray(alpha).filter(ImageFilter.MaxFilter(9))); cell = lambda i, j: grow[int(i * h / n):int(np.ceil((i + 1) * h / n)), int(j * h / n):int(np.ceil((j + 1) * h / n))].max() > 90; F = []
    for i in range(n):
        for j in range(n):
            if cell(i, j): a = i * (n + 1) + j; F += [(a, a + 1, a + n + 2), (a, a + n + 2, a + n + 1)] if (i + j) % 2 else [(a, a + 1, a + n + 1), (a + 1, a + n + 2, a + n + 1)]
    face(q, B, sheet, P, uv, np.array(F), .2, False, N, own=.85)
    for name, (p, r) in BONES.items():
        m, k = (12, 7) if name != 'claw' else (7, 7); s = np.r_[0, np.linspace(.012, 1, m) ** .95]; line = spline(np.array(p) / 900, at=s); C, Z = sheet(line), sheet.normal(line); t = unit(np.gradient(C, axis=0)); side = np.cross(t, Z); R = np.interp(s, np.linspace(0, 1, len(r)), r); R *= 1 + .10 * np.cos(s * np.pi * 6) * (s < .9); R[0] *= .15
        flat = np.gradient(line, axis=0); flat /= np.linalg.norm(flat, axis=1)[:, None]; flat = np.stack([-flat[:, 1], flat[:, 0]], 1); a = np.arange(k + 1) / k * 2 * np.pi; way = np.sign(np.einsum('ij,ij->i', sheet(line + flat * .01) - C, side))[:, None]
        Q = (C[:, None] + R[:, None, None] * (np.cos(a)[None, :, None] * side[:, None] + np.sin(a)[None, :, None] * Z[:, None])).reshape(-1, 3); U = (line[:, None] + flat[:, None] * (np.cos(a) * way * np.minimum(R[:, None] * 3.4, 13) / 900)[..., None]).reshape(-1, 2).clip(.002, .998)
        G = np.array([f for i in range(m) for j in range(k) for b in [i * (k + 1) + j] for f in ((b, b + 1, b + k + 2), (b, b + k + 2, b + k + 1))]); mid = np.repeat(C, k + 1, 0); g = np.cross(Q[G[:, 1]] - Q[G[:, 0]], Q[G[:, 2]] - Q[G[:, 0]]); G = np.where((np.einsum('ij,ij->i', g, (Q - mid)[G].mean(1)) > 0)[:, None], G, G[:, ::-1]); put(q, B, sheet.bone(Q), Q, U, G, .3)


def skin(im):
    """The old picture four times finer, with grain and creases in the skin, as bright as before."""
    big = np.asarray(kalums.leaf(im), float); h, w = big.shape[:2]; y, x = np.mgrid[:h, :w] / 4.; C = big[..., :3]; L = C.mean(2); n = kalums.noise(x * .9, y * .9) * .5 + kalums.noise(x * 2.1 + 9, y * 2.1) * .3 + kalums.noise(x * .22, y * .22 + 5) * .6
    soft = np.asarray(Image.fromarray(L.clip(0, 255).astype('uint8')).filter(ImageFilter.GaussianBlur(5)), float); crease = np.exp(-(kalums.noise(x * .35 + n * 1.2, y * .12) / .11) ** 2); C = C * (1 + .13 * n - .22 * crease * (L < 90))[..., None] + ((L - soft) * .8)[..., None]; A = big[..., 3]; ok = A > 128; C *= np.asarray(im, float)[np.asarray(im)[..., 3] > 128][:, :3].mean() / C.clip(0, 255)[ok].mean()
    return Image.fromarray(np.concatenate([C.clip(0, 255), A[..., None]], 2).round().astype('uint8'), 'RGBA')


def make(content, out, k):
    src, folder = os.path.join(content, ITEM, k), os.path.join(out, ITEM, k); os.makedirs(folder, exist_ok=True); name = next(f for f in os.listdir(src) if f.lower().endswith('.bmd')); m = bmd.load(os.path.join(src, name)); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; own = 'own' + name[:-4].lower()
    im = mufiles.read(os.path.join(src, next(f for f in os.listdir(src) if f.lower() == q.file.lower().replace('.tga', '.ozt')))).convert('RGBA'); a = np.asarray(im, float); mean = a[a[..., 3] > 128][:, :3].mean()
    sheets = [Sheet(q, B, side, CUTS[k]) for side in (1, -1)]; [setattr(x, 'im', im) for x in sheets]; q.v, q.n, q.t, q.f = [], [], [], []; [globals()[WINGS[k]](q, B, s) for s in sheets]; pic = plumage(mean) if k == '001' else skin(im)
    mufiles.write(pic, os.path.join(folder, own + '.ozt')); q.file = own + '.tga'; bmd.save(m, os.path.join(folder, name)); print(k, len(q.v), len(q.f), [s.bones for s in sheets], 'mean', round(mean))


WINGS = {'001': 'heaven', '002': 'satan'}; CUTS = {'001': (11., 71., 112.), '002': (8., 43., 91.)}      # where the bones turn
if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or WINGS: make(content, out, k)
