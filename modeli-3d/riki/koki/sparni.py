"""sparni.py <Content> <out Content> [001 002]: the wings a hero wears (item/12-wings), built anew on the picture of the old ones.

A wing was a flat sheet of sixteen faces with a picture of 128 x 128 on it.  001 Wings of Heaven is now made of feathers: long ones at the tip, rows of shorter
ones that lie over each other like shingles on both sides, a tail at the body, a rounded arm in front.  002 Wings of Satan has bones as round tubes with claws
and a skin that billows between them.  Everything is laid out on the old picture (u, v) and lifted from there onto the old sheet, so size, place and outline stay.
The bones of a wing turn about upright lines, so a point belongs to the bone in whose strip it lies, as in the old sheet, and the wing bends where it used to.
"""
import copy, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image, ImageDraw, ImageFilter
import bmd, detail, mufiles, kalums
from zobeni import put, unit
ITEM = 'item/12-wings'


def plate(x, y, soft=2e-5):
    """A thin plate through the points: places in the picture -> points in space, smooth in between."""
    kern = lambda a: (lambda r2: np.where(r2 > 0, r2 * np.log(np.maximum(r2, 1e-20)) / 2, 0))(((a[:, None] - x[None]) ** 2).sum(2)); n = len(x); L = np.c_[np.ones(n), x]; A = np.block([[kern(x) + soft * np.eye(n), L], [L.T, np.zeros((3, 3))]]); w = np.linalg.solve(A, np.r_[y, np.zeros((3, y.shape[1]))])
    return lambda a: kern(a) @ w[:n] + np.c_[np.ones(len(a)), a] @ w[n:]


class Sheet:
    """One old wing as a smooth surface: a place in the picture -> a point, the way the sheet faces there and its bone."""
    def __init__(self, q, B, side, cuts=None, wide=1., where=None, soft=2e-5):
        self.wide = np.array([wide, 1.]); self.flat = cuts is not None; self.paint = 1.; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); at = {}
        for f in q.f:
            if P[list(f[0][:3]), 0].mean() * side > 0 and (where is None or where(np.mean([q.t[t][:2] for t in f[2][:3]], 0), {q.v[i][0] for i in f[0][:3]})):
                for i, t in zip(f[0][:3], f[2][:3]): at[i] = np.array(q.t[t][:2]) * self.wide
        k = list(at); self.at, self.own, self.old = np.array([at[i] for i in k]), np.array([q.v[i][0] for i in k]), P[k]; self.f = plate(self.at, P[k], soft); self.side, self.cuts = side, cuts
        names = sorted({(round(abs(P[i, 0])), q.v[i][0]) for i in k}); self.bones = [b for b in dict.fromkeys(b for _, b in names)]; self.bones.sort()

    def __call__(self, uv): return self.f(np.asarray(uv, float).reshape(-1, 2))

    def normal(self, uv, e=.02):
        uv = np.asarray(uv, float).reshape(-1, 2); n = unit(np.cross(self(uv + [e, 0]) - self(uv - [e, 0]), self(uv + [0, e]) - self(uv - [0, e]))); return n * np.sign(n[:, 1:2] + 1e-9)      # towards the back

    def bone(self, P):
        if self.cuts is None: return self.own[((P[:, None] - self.old[None]) ** 2).sum(2).argmin(1)]
        return np.array(self.bones)[np.searchsorted(self.cuts, np.abs(P[:, 0]))]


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


def plumage(mean, sharp=False, tint=(1, 1, 1)):
    """The picture with eight feathers side by side, quill below, tip above; grey like the old wing."""
    k = 2; W, H = WIDE * k, TALL * k; w = W // KINDS; out = np.zeros((H, W, 4)); rng = np.random.default_rng(7)
    for c in range(KINDS):
        s = 1 - (np.arange(H)[:, None] + .5) / H; x = (np.arange(w)[None] + .5) / w * 2 - 1; s, x = np.broadcast_arrays(s, x); kind = 0 if c < 3 else 1 if c < 6 else 2; lean = (.34, .1, 0)[kind] * (-1 if c % 2 else 1); long = (9., 5., 3.)[kind]
        mid = lean * .5 * (s - .15) ** 2 * (1 if kind else 1.2); y = x - mid; tip = (.80, .78, .66)[kind]; wide = np.where(s < tip, np.minimum(1, (s / .16).clip(0) ** .6), np.sqrt((1 - ((s - tip) / (.985 - tip)).clip(0, 1) ** (2.2, 2.4, 2.)[kind]).clip(0))) * (.80, .84, .9)[kind]
        if sharp: a = (.36, .36, .5)[kind]; wide = np.where(s < a, np.minimum(1, (s / .2).clip(0) ** .7), (1 - ((s - a) / (.985 - a)).clip(0, 1) ** (1.35, 1.5, 1.8)[kind]).clip(0)) * .88
        if kind == 0: wide = wide * np.where(y * lean < 0, 1 - .28 * s, 1)
        barb = s * long + .55 - np.abs(y) * (.95, .8, .62)[kind]; row = barb * (26, 24, 20)[kind]; n = np.floor(row).astype(int) % 997; table = rng.random(997); each = table[n]
        cut = np.zeros_like(s)
        for side in (-1, 1):                                                                                             # the vane is torn here and there, along its barbs
            for g in rng.uniform(.25, .93, (4, 3, 2)[kind]): at = g * long + .1; d = (barb - at) / (.035 + .05 * np.abs(y)); cut = np.maximum(cut, np.where(y * side > .32 + .3 * rng.random(), np.exp(-d ** 2 * 2.5), 0))
        edge = (wide - np.abs(y) - .05 * (each - .5) * (s < .97) - cut * .5) * w / 2; down = np.where(s < .2, (each > .45) * .5 + .5, 1.)
        a = np.clip(edge / 1.6 + .5, 0, 1) * down; quill = np.clip((.045 * (1.15 - s) + .012 - np.abs(y)) * w / 2 + .5, 0, 1) * (s < .96); a = np.maximum(a, quill)
        line = .5 + .5 * np.cos(2 * np.pi * row); v = .80 + .12 * s + .05 * (each - .5) * 2 - .085 * (1 - line); v -= .22 * np.clip(1 - s / .32, 0, 1) ** 1.3; v -= .16 * np.clip(np.abs(y) / np.maximum(wide, .05), 0, 1) ** 4; v -= .11 * np.exp(-((y - .07) / .06) ** 2); v += .05 * np.sin(s * 9 + c) * .6; shade = ((y + .12) / .6).clip(0, 1) ** 1.2 * (1 - .5 * quill) * sharp; v = v * (1.06 - .36 * shade)                  # the blades of the Wings of Soul are light above and blue below
        v = v * (1 - quill) + (.97 - .12 * (y > .008)) * quill; v *= (1, .95, .9, 1, .94, .88, .98, .9)[c]; out[:, c * w:(c + 1) * w, :3] = v[..., None] * (1 + shade[..., None] * [-.06, -.01, .08]); out[:, c * w:(c + 1) * w, 3] = a
    solid = out[..., 3] > .5; C = out[..., :3]; C *= mean / 255 / C[solid].mean(); C = C * np.array(tint); im = Image.fromarray((np.concatenate([C.clip(0, 1), out[..., 3:]], 2) * 255).round().astype('uint8'), 'RGBA'); return im.resize((WIDE, TALL), Image.LANCZOS)


def feather(q, B, sheet, root, tip, width, kind, lift=(0, 0), bow=.06, seg=6, across=2, twist=.5, back=True, fold=.5, glow=None, both=False, path=None):
    """A strip from the root to the tip (places in the picture), or along `path`; `lift` is how far it lies off the sheet at either end."""
    if path is not None: root, tip = path[0], path[-1]
    root, tip = np.asarray(root, float), np.asarray(tip, float); d = tip - root; side = np.array([-d[1], d[0]]); s = np.linspace(0, 1, seg + 1); line = root + d * s[:, None] + side * (bow * (np.sin(np.pi * s) * .6 - s ** 2 * .9))[:, None]; line = line if path is None else spline(path, at=s)
    t = np.gradient(line, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]; r = np.stack([-t[:, 1], t[:, 0]], 1); x = np.linspace(-1, 1, across + 1); uv = (line[:, None] + r[:, None] * (x[None, :, None] * width / 2)).reshape(-1, 2); C, N = np.repeat(sheet(line), across + 1, 0), np.repeat(sheet.normal(line), across + 1, 0)
    P = sheet(uv); X, S = np.tile(x, seg + 1), np.repeat(s, across + 1); off = lift[0] + (lift[1] - lift[0]) * S + twist * X * (.3 + .7 * S) * sheet.side + fold * (1 - np.abs(X)) * (1 if back else -1); P = P + N * off[:, None]
    col = (kind + .5 + X * .485) / KINDS; U = np.stack([col, 1 - S * .985 - .006], 1); w = across + 1; F = [f for i in range(seg) for j in range(across) for a in [i * w + j] for f in ((a, a + 1, a + w + 1), (a, a + w + 1, a + w))]; N = N if sheet.flat or not back else -N; face(q, B, sheet, P, U, F, .2, back, N); glow and face(glow, B, sheet, P, uv / sheet.wide, F, .2, back, N)
    if both: face(q, B, sheet, P - N * .25 * (-1 if back else 1), U, F, .2, not back, -N)                                            # a wing with two sides is lit from both


def row(rng, q, B, sheet, a, b, n, width, kinds, lift, inset=0., **kw):
    """n feathers side by side: roots along the line a, tips along the line b."""
    for i, s in enumerate(inset + (1 - 2 * inset) * (np.arange(n) + .5) / n):
        j = rng.normal(0, 1, 3); A, Z = spline(a, at=s), spline(b, at=s + j[0] * .12 / n); Z = A + (Z - A) * (1 + .035 * j[1]); feather(q, B, sheet, A, Z, width * (1 + .06 * j[2]), kinds[i % len(kinds)], lift, **kw)


def limb(q, B, sheet, arm, radii, n=17, k=7, glow=None):
    """The rounded front edge of a wing."""
    line = spline(arm, n); s = np.linspace(0, 1, n); C, N = sheet(line), sheet.normal(line); t = unit(np.gradient(C, axis=0)); out = np.cross(t, N); r = np.interp(s, np.linspace(0, 1, len(radii)), radii); a = np.arange(k + 1) / k * 2 * np.pi
    P = np.concatenate([C[:, None] + r[:, None, None] * (np.cos(a)[None, :, None] * out[:, None] + np.sin(a)[None, :, None] * N[:, None])], 1).reshape(-1, 3); U = np.stack([(3.5 + .25 * np.cos(np.tile(a, n))) / KINDS, .3 + .35 * np.abs(np.repeat(s, k + 1) * 6 % 2 - 1)], 1)
    F = np.array([f for i in range(n - 1) for j in range(k) for a in [i * (k + 1) + j] for f in ((a, a + 1, a + k + 2), (a, a + k + 2, a + k + 1))]); mid = np.repeat(C, k + 1, 0); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); F = np.where((np.einsum('ij,ij->i', g, (P - mid)[F].mean(1)) > 0)[:, None], F, F[:, ::-1])
    for m, uv in ((q, U), (glow, np.repeat(line, k + 1, 0) / sheet.wide)):
        if m: first = len(m.v); put(m, B, sheet.bone(P), P, uv, F, .3); sheet.flat and soften(m, B, first, P, np.repeat(N, k + 1, 0), .5)


def heaven(q, B, sheet):
    px = lambda p: np.asarray(p, float) / 900; rng = np.random.default_rng(3); rows = lambda *a, **k: row(rng, q, B, sheet, *a, **k)
    arm = px([(25, 560), (30, 470), (60, 415), (150, 378), (240, 300), (320, 205), (390, 165), (470, 150), (545, 158)])      # from the body to the wrist, a little inside the edge
    root = px([(560, 200), (540, 215), (500, 235), (440, 262), (370, 300), (300, 345), (220, 398), (150, 440), (100, 480), (75, 520), (62, 570)]); ends = px([(880, 22), (885, 120), (842, 205), (795, 290), (725, 352), (630, 420), (530, 492), (420, 560), (330, 610), (245, 640), (180, 660)])
    tail0 = px([(100, 520), (82, 528), (64, 536), (48, 540), (36, 540)]); tail1 = px([(262, 720), (318, 800), (255, 866), (165, 862), (88, 800)])
    rows(root, ends, 27, .052, (0, 1, 2, 0, 2, 1), (.1, .1), bow=-.10, seg=6, twist=.9)                                       # flight feathers
    rows(tail0, tail1, 9, .055, (4, 1, 5, 2), (.2, .9), bow=-.12, seg=5, twist=.8)                                                       # the tail at the body
    arm2 = spline(arm, at=np.linspace(.06, 1, 11)); way = lambda f: root * (1 - f) + ends * f
    lead = arm2[::-1]
    for back in (True, False):
        o = 1 if back else -1
        rows(lead * .35 + root * .65, way(.50), 24, .050, (3, 4, 5), (1.7 * o, .55 * o), bow=-.08, seg=4, twist=.7, back=back)
        rows(lead * .7 + root * .3, way(.27), 24, .046, (4, 3, 5), (2.5 * o, 1.3 * o), bow=-.06, seg=3, twist=.6, back=back)
        rows(lead * .93 + root * .07, way(.09), 25, .042, (6, 7), (3.0 * o, 2.1 * o), bow=-.04, seg=2, twist=.5, back=back)
        rows(lead * 1.02 - root * .02, lead * .45 + root * .55, 26, .040, (7, 6), (2.6 * o, 3.0 * o), bow=-.03, seg=2, twist=.4, back=back)
    for a, b in (((455, 165), (512, 72)), ((470, 168), (545, 110)), ((440, 172), (478, 104))): feather(q, B, sheet, px(a), px(b), .05, 6, (1, 1.5), bow=.1, seg=3)              # the tuft at the wrist
    limb(q, B, sheet, arm, [2.2, 3.4, 3.3, 2.8, .6])


def lining(q, B, sheet, a, b, n=14, m=4):
    """A plain sheet under the roots of the feathers, so that no gap opens where the wing bends."""
    a, b = spline(a, n), spline(b, n); s = np.linspace(0, 1, m); uv = (a[:, None] * (1 - s[:, None]) + b[:, None] * s[:, None]).reshape(-1, 2); N = sheet.normal(uv); P = sheet(uv); U = np.stack([(4.62 + .12 * np.tile(s, n)) / KINDS, .35 + .2 * np.repeat(np.arange(n) % 2, m)], 1); F = np.array([f for i in range(n - 1) for j in range(m - 1) for c in [i * m + j] for f in ((c, c + 1, c + m + 1), (c, c + m + 1, c + m))])
    for back in (True, False): face(q, B, sheet, P + N * (.3 if back else -.3), U, F, .2, back, -N if back else N)


# The Wings of Dragon and of Soul show one place of their picture in several parts, so they are laid out on a front view of the old wing: (x, height) -> picture.
SIZE, LOW, SOUL = (134., 206.), 146., ((156., 236.), 101.)
def view(p, to=(SIZE, LOW)): p = np.asarray(p, float).reshape(-1, 2); return np.stack([(p[:, 0] + 2) / to[0][0], (to[1] - p[:, 1]) / to[0][1]], 1)


ARM = (17, 20, 43, 46)          # bones of the arm of the Wings of Soul: they turn about much more than the feathers beside them
# the blades of the old wing as (x, height), from the top down: from the arm to the tip
BLADES = [[(68, 65), (95, 75), (119, 81), (133, 96.5)], [(60, 57), (90, 62), (120, 66), (137, 70), (150, 81.5)], [(51, 48), (85, 50), (118, 47), (141, 54)], [(43, 40), (80, 37.5), (112, 32.5), (135, 35)], [(35, 31), (70, 24.5), (103, 18.5), (126.5, 23)],
          [(28, 22), (55, 12.5), (83, 4.5), (101, 5.6)], [(21, 13), (42, 3.5), (64, -5), (83, -4)], [(14, 4), (32, -7), (50, -13), (67, -10.5)], [(7, -9), (18, -21), (30, -29), (46, -33)]]
LEAD = [(1.5, -26), (3, -10), (7, 1), (20, 19), (34, 36), (50, 50), (66, 63), (80, 71), (93, 76.5), (104, 79)]
TAIL = [[(7, -33), (22, -44), (40, -52), (59, -57.5), (82, -63.5)], [(8, -38), (26, -54), (50, -66), (73, -79), (88, -98)], [(11, -45), (27, -69), (45, -86), (64, -104), (73, -131.5)]]; UNDER = [(1.5, -29), (8, -44), (16, -57), (26, -71), (37, -85), (47, -96)]


def soul(q, B, sheet, glow=None):
    """A pointed feather along each blade of the old wing, shorter ones between them, and shingles over their roots."""
    at = lambda p: view(p, SOUL) * sheet.wide; u = 1 / SOUL[0][1]; rng = np.random.default_rng(5); rows = lambda *a, **k: row(rng, q, B, sheet, *a, glow=glow, **k); blades = [at(b) for b in (TAIL if sheet.tail else BLADES)]; arm = at(UNDER if sheet.tail else LEAD)
    whole = sheet.own, sheet.old; free = ~np.isin(sheet.own, ARM); sheet.own, sheet.old = sheet.own[free], sheet.old[free]; n = len(blades); way = lambda f: np.array([spline(b, at=f) for b in blades])
    for i, b in enumerate(blades):
        if i:
            for k, to in ((1, .76), (0, .66)) if sheet.tail else ((0, .70),): f = (.5,) if not sheet.tail else (.36 + .28 * k,); m = np.array([spline(blades[i - 1], at=t) * (1 - f[0]) + spline(b, at=t) * f[0] for t in np.linspace(0, to, 5)]); feather(q, B, sheet, 0, 0, (15 if sheet.tail else 14) * u, 2 - (i + k) % 2, (-.9, -.7), seg=6, twist=.6, glow=glow, both=True, path=m)
        feather(q, B, sheet, 0, 0, (17 if sheet.tail else 15 + 3 * (i > 4)) * u, i % 3, (.4, .2), seg=8, twist=1.1, fold=.9, glow=glow, both=True, path=b)
    lead = spline(arm, at=np.linspace(.02, .55, n) if sheet.tail else np.linspace(.86, .06, n)); lining(q, B, sheet, lead, way(.25), n=8 if sheet.tail else 14, m=3)
    for back in (True, False):
        o = 1 if back else -1
        if sheet.tail: rows(way(.04), way(.46), 7, 12 * u, (3, 4, 5), (1.6 * o, .5 * o), inset=.1, bow=-.05, seg=4, twist=.7, back=back); rows(lead * .7 + way(0) * .3, way(.27), 7, 11 * u, (4, 6, 5), (2.2 * o, 1.2 * o), inset=.08, bow=-.04, seg=3, twist=.6, back=back)
        else: rows(way(.0), way(.42), 20, 13 * u, (3, 4, 5), (1.8 * o, .8 * o), inset=.03, bow=-.05, seg=4, twist=.7, back=back); rows(lead * .6 + way(0) * .4, way(.24), 20, 12 * u, (4, 3, 5), (2.5 * o, 1.4 * o), inset=.03, bow=-.05, seg=3, twist=.6, back=back); rows(lead * .98 + way(0) * .02, way(.09), 20, 11 * u, (6, 7), (2.7 * o, 2.2 * o), inset=.03, bow=-.04, seg=2, twist=.5, back=back)
    sheet.own, sheet.old = whole; limb(q, B, sheet, arm, [1., 2., 1.9, 1.3, .4] if sheet.tail else [2., 3., 3.2, 3., 2.6, 1.6, .4], n=11 if sheet.tail else 19, glow=glow)


# ---- skin and bones -------------------------------------------------------------------------------------------------------------------------------------
# lines on the old picture (900 x 900) with the thickness of the bone along them
BONES = {'arm': ([(28, 445), (70, 418), (130, 385), (205, 318), (280, 225), (330, 160), (368, 112)], [4.6, 4.2, 3.6, 3.3, 3.4, 4.2]), 'lead': ([(355, 112), (390, 92), (450, 92), (560, 112), (680, 108), (790, 106), (872, 126)], [4.4, 3.6, 2.7, 2.3, 2., 1.5, .25]),
         'two': ([(372, 118), (450, 196), (540, 286), (620, 385), (688, 480), (732, 572)], [3.6, 2.5, 2., 1.8, 1.7, 1.3, .2]), 'three': ([(372, 124), (420, 235), (480, 355), (520, 470), (542, 570), (563, 682)], [3.2, 2.2, 1.8, 1.7, 1.6, 1.3, .2]),
         'four': ([(366, 126), (377, 250), (370, 400), (345, 560), (312, 700), (284, 872)], [3.4, 2.4, 2., 1.8, 1.8, 1.4, .2]), 'body': ([(28, 452), (26, 600), (21, 740), (17, 886)], [3.4, 2.2, 1.7, 1.5, .2]), 'claw': ([(366, 130), (352, 92), (338, 50), (311, 6)], [4., 3.6, 2.4, .2])}


def bat(q, B, sheet, bones, n=(30, 30), swell=6.5, near=62, glow=None, hems=(), kinds=('arm', 'claw')):
    """A wing of skin: round bones along lines on the old picture and a skin that billows between them.  `bones`: line in (u, v), thickness along it."""
    lines = {k: spline(np.array(b[0]) * sheet.wide, 40) for k, b in bones.items()}; gx, gy = n; uv = np.stack(np.meshgrid(np.linspace(.003, .997, gx + 1), np.linspace(.003, .997, gy + 1)), 2).reshape(-1, 2) * sheet.wide; alpha = np.asarray(sheet.im)[..., 3]; h, w = alpha.shape
    dist = np.min([np.linalg.norm(uv[:, None] - l[None], axis=2).min(1) for k, l in [*lines.items(), *enumerate(hems)] if k not in ('claw', 'spur')], 0) * 900; N = sheet.normal(uv); P = sheet(uv) + N * (swell * (1 - np.exp(-(dist / near) ** 2)) - .6)[:, None]
    grow = np.asarray(Image.fromarray(alpha).filter(ImageFilter.MaxFilter(9))); cell = lambda i, j: grow[int(i * h / gy):int(np.ceil((i + 1) * h / gy)), int(j * w / gx):int(np.ceil((j + 1) * w / gx))].max() > 90; F = []
    for i in range(gy):
        for j in range(gx):
            if cell(i, j): a = i * (gx + 1) + j; F += [(a, a + 1, a + gx + 2), (a, a + gx + 2, a + gx + 1)] if (i + j) % 2 else [(a, a + 1, a + gx + 1), (a + 1, a + gx + 2, a + gx + 1)]
    for m in (q, glow):
        if m: face(m, B, sheet, P, uv / sheet.wide, np.array(F), .2, False, N, own=.85)
        if m and not sheet.flat: face(m, B, sheet, P + N * .25, uv / sheet.wide, np.array(F), .2, True, -N, own=.85)               # the other side has its own light
    for name, b in bones.items():
        p, r = b[:2]; m, k = (7 if name in ('claw', 'spur') else 12), 7; s = np.r_[0, np.linspace(.012, 1, m) ** .95]; line = spline(np.array(p) * sheet.wide, at=s); C, Z = sheet(line), sheet.normal(line); t = unit(np.gradient(C, axis=0)); side = np.cross(t, Z); R = np.interp(s, np.linspace(0, 1, len(r)), r); R *= 1 + .10 * np.cos(s * np.pi * 6) * (s < .9); R[0] *= .15
        flat = np.gradient(line, axis=0); flat /= np.linalg.norm(flat, axis=1)[:, None]; flat = np.stack([-flat[:, 1], flat[:, 0]], 1); a = np.arange(k + 1) / k * 2 * np.pi; way = np.sign(np.einsum('ij,ij->i', sheet(line + flat * .01) - C, side))[:, None]
        Q = (C[:, None] + R[:, None, None] * (np.cos(a)[None, :, None] * side[:, None] + np.sin(a)[None, :, None] * Z[:, None])).reshape(-1, 3); U = ((line[:, None] + flat[:, None] * (np.cos(a) * way * np.minimum(R[:, None] * 3.4, 13) / 900 * sheet.paint)[..., None]).reshape(-1, 2) / sheet.wide).clip(.002, .998)
        G = np.array([f for i in range(m) for j in range(k) for b in [i * (k + 1) + j] for f in ((b, b + 1, b + k + 2), (b, b + k + 2, b + k + 1))]); mid = np.repeat(C, k + 1, 0); g = np.cross(Q[G[:, 1]] - Q[G[:, 0]], Q[G[:, 2]] - Q[G[:, 0]]); G = np.where((np.einsum('ij,ij->i', g, (Q - mid)[G].mean(1)) > 0)[:, None], G, G[:, ::-1]); put(q, B, sheet.bone(Q), Q, U, G, .3); glow and put(glow, B, sheet.bone(Q), Q, U, G, .3)


def satan(q, B, sheet): bat(q, B, sheet, {k: (np.array(p) / 900, r) for k, (p, r) in BONES.items()})


# lines on that view, thickness, and which bone moves them up to which part of the line: (right, left, end)
DRAGON = {'arm': ([(3, 6), (12, 13), (20, 22), (27, 34), (29, 45), (32, 55), (35, 65)], [3., 3.1, 2.8, 2.8, 2.3, 2.3, 2.9], [(45, 17, 1)]), 'lead': ([(35, 65), (56, 79), (80, 94), (97, 119), (107, 140)], [2.9, 2.2, 2.1, 1.4, .2], [(49, 21, .53), (50, 22, 1)]),
          'two': ([(79, 94), (99, 92), (118, 84)], [1.9, 1.2, .2], [(53, 25, 1)]), 'mid': ([(36, 63), (58, 63), (82, 60), (105, 62), (126, 66)], [2.6, 1.8, 1.7, 1.2, .2], [(55, 27, .53), (56, 28, 1)]), 'three': ([(36, 62), (57, 57), (79, 46), (97, 31)], [2.4, 1.7, 1.4, .2], [(59, 31, 1)]),
          'four': ([(36, 60), (47, 40), (57, 22), (64, 4)], [2.3, 1.6, 1.3, .2], [(63, 35, 1)]), 'five': ([(27, 34), (31, 24), (35, 12)], [2., 1.2, .2], [(71, 43, 1)]), 'claw': ([(35, 65), (29, 68.5), (22, 71), (13, 72)], [3., 2.7, 1.8, .2], [(48, 20, 1)]), 'spur': ([(27, 35), (22.5, 38), (19, 38.5), (14, 38)], [2.8, 2.4, 1.5, .2], [(45, 17, 1)])}
LOWER = {'lead': ([(4, 5), (13, -8), (21, -20), (28, -38), (33, -57)], [2.4, 2., 1.8, 1.2, .2], [(76, 73, .45), (77, 74, 1)]), 'two': ([(21, -20), (30, -27), (38, -33)], [1.6, 1., .2], [(77, 74, 1)]), 'three': ([(5, 5), (17, 2), (28, -3), (38, -11), (48, -19)], [2., 1.5, 1.3, .9, .2], [(76, 73, .55), (77, 74, 1)])}
AWAY = 70.                                                                                                                # the small lower wing lies apart in the picture
for t, o in ((DRAGON, 0), (LOWER, AWAY)): t.update({k: (view(np.add(v[0], (o, 0))), *v[1:]) for k, v in t.items()})
# the edge of the skin: the tips, with an arc between each two
HEMS = [(0, 6), (28, -4), None, (35, 12), None, (64, 4), None, (97, 31), None, (126, 66), None, (118, 84), None, (107, 140)], [(4, 5), (17, 2), (28, -3), (38, -11), (48, -19), None, (38, -33), None, (33, -57)]
HEMS = [[p and tuple(view(np.add(p, (o, 0)))[0]) for p in h] for h, o in zip(HEMS, (0, AWAY))]; FLANK = view([(0, 6), (14, 2), (28, -4)])


def low(q, f): b = {q.v[i][0] for i in f[0][:3]}; return b <= {14, 73, 74, 76, 77} and not b <= {14}


def front(im, q, P, k=(512, 512), place=None, fade=0):
    """The old wing seen from the front, in the colours of its picture: a picture for the front view.  A glow fades (`fade`) beyond the edge of the old wing."""
    w, h = k; out = np.zeros((h, w, 3)); deep = np.full((h, w), 1e9); a = np.asarray(im.convert('RGB').resize((im.size[0] * 4, im.size[1] * 4), Image.BICUBIC), float); ah, aw = a.shape[:2]
    for f in q.f:
        X = P[list(f[0][:3])]
        if X[:, 0].mean() < 0: continue
        v = (place(X[:, [0, 2]]) if place else view(X[:, [0, 2]] + [AWAY * low(q, f), 0])) * [w, h]; T = np.array([q.t[t][:2] for t in f[2][:3]]); lo, hi = np.floor(v.min(0)).astype(int).clip(0), np.ceil(v.max(0)).astype(int) + 1; x, y = np.meshgrid(np.arange(lo[0], min(hi[0], w)), np.arange(lo[1], min(hi[1], h))); M = np.c_[v[1] - v[0], v[2] - v[0]]
        if abs(np.linalg.det(M)) < 1: continue
        b = np.einsum('ij,...j->...i', np.linalg.inv(M), np.stack([x, y], 2) + .5 - v[0]); b = np.dstack([1 - b.sum(2), b]); z = b @ X[:, 1]; yy, xx = y, x; ok = (b.min(2) > -.01) & (z < deep[yy, xx]); uv = b @ T; c = a[(uv[..., 1] * ah).astype(int).clip(0, ah - 1), (uv[..., 0] * aw).astype(int).clip(0, aw - 1)]; out[yy[ok], xx[ok]] = c[ok]; deep[yy[ok], xx[ok]] = z[ok]
    full = kalums.grow(out, deep < 1e8, 40)
    if fade: full = full * np.where(deep < 1e8, 1, np.asarray(Image.fromarray(((deep < 1e8) * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(fade)), float) / 127).clip(0, 1)[..., None]
    return Image.fromarray(full.clip(0, 255).astype('uint8')).filter(ImageFilter.GaussianBlur(1.2))


def trim(m, im):
    """Only the faces of a glow on which the picture is not black."""
    w, h = im.size; a = np.asarray(im.convert('RGB').filter(ImageFilter.MaxFilter(5)), int).max(2); ab = np.array([[1, 0], [0, 1], [0, 0], [.5, .5], [.5, 0], [0, .5], [.33, .33], [.66, .17], [.17, .66], [.17, .17]]); ab = np.c_[ab, 1 - ab.sum(1)]; keep = []
    for f in m.f:
        uv = ab @ np.array([m.t[t][:2] for t in f[2][:3]])
        if a[(uv[:, 1] * h).astype(int).clip(0, h - 1), (uv[:, 0] * w).astype(int).clip(0, w - 1)].max() > 26: keep.append(f)
    for i, name in enumerate('vnt'):
        new = {k: j for j, k in enumerate(sorted({k for f in keep for k in f[i][:3]}))}; old = getattr(m, name); setattr(m, name, [old[k] for k in new]); keep = [tuple(tuple(new[x] for x in g[:3]) + tuple(g[3:]) if j == i else g for j, g in enumerate(f)) for f in keep]
    m.f = keep


def membrane(im, table, hem, root):
    """The picture with everything beyond the skin cut away."""
    k = 2; w, h = im.size[0] * k, im.size[1] * k; edge = []; tips = [p for p in hem]
    for i, p in enumerate(tips):
        if p is None: a, b = np.array(tips[i - 1]), np.array(tips[i + 1]); c = (a + b) / 2; c = c + (root - c) * .30; edge += [tuple((1 - t) ** 2 * a + 2 * t * (1 - t) * c + t * t * b) for t in np.linspace(.06, .94, 12)]
        else: edge.append(p)
    top = [tuple(p) for n in ('lead', 'arm') if n in table for p in spline(table[n][0], 20)[::-1]] or []; out = []
    for bare in (False, True):                                                                                            # with the bones for the picture, without them for the skin
        mask = Image.new('L', (w, h)); d = ImageDraw.Draw(mask); d.polygon([(x * w, y * h) for x, y in edge + top], fill=255)
        for n, (p, r, _) in table.items():
            if not bare: [d.ellipse((x * w - z, y * h - z, x * w + z, y * h + z), fill=255) for (x, y), z in zip(spline(p, 60), np.interp(np.linspace(0, 1, 60), np.linspace(0, 1, len(r)), r) * .95 * h / SIZE[1] + 2.5)]
        out.append(Image.fromarray(np.dstack([np.asarray(im.convert('RGB')), np.asarray(mask.resize(im.size, Image.LANCZOS))]), 'RGBA'))
    return out


def dragon(q, B, sheet, glow=None):
    table = LOWER if sheet.tail else DRAGON; sheet.paint = .82; one = sheet.side < 0; own, old = [], []
    for p, r, parts in table.values():
        s = np.linspace(0, 1, 30); P = sheet(spline(np.array(p) * sheet.wide, at=s)); old.append(P); own += [next(b[one] for b in parts if x <= b[2]) for x in s]
    if not sheet.tail: s = np.linspace(0, 1, 12); old.append(sheet(spline(FLANK * sheet.wide, at=s))); own += [14] * 4 + [(76, 73)[one]] * 8
    sheet.own, sheet.old = np.array(own), np.concatenate(old); hem = spline(FLANK * sheet.wide, 20); full = sheet.im; sheet.im = sheet.skin; bat(q, B, sheet, table, n=(24, 14) if sheet.tail else (36, 20), swell=4.2, near=70, glow=glow, hems=() if sheet.tail else (hem,)); sheet.im = full


def skin(im, k=4):
    """The old picture four times finer, with grain and creases in the skin, as bright as before."""
    big = np.asarray(kalums.leaf(im, k) if k > 1 else im, float); h, w = big.shape[:2]; y, x = np.mgrid[:h, :w] / 4.; C = big[..., :3]; L = C.mean(2); n = kalums.noise(x * .9, y * .9) * .5 + kalums.noise(x * 2.1 + 9, y * 2.1) * .3 + kalums.noise(x * .22, y * .22 + 5) * .6
    soft = np.asarray(Image.fromarray(L.clip(0, 255).astype('uint8')).filter(ImageFilter.GaussianBlur(5)), float); crease = np.exp(-(kalums.noise(x * .35 + n * 1.2, y * .12) / .11) ** 2); C = C * (1 + .13 * n - .22 * crease * (L < 90))[..., None] + ((L - soft) * .8)[..., None]; A = big[..., 3]; ok = A > 128; C *= np.asarray(im, float)[np.asarray(im)[..., 3] > 128][:, :3].mean() / C.clip(0, 255)[ok].mean()
    return Image.fromarray(np.concatenate([C.clip(0, 255), A[..., None]], 2).round().astype('uint8'), 'RGBA')


def used(im, q):
    """The mean colour of the places in the picture which the old faces show."""
    w, h = im.size; mask = Image.new('L', im.size); d = ImageDraw.Draw(mask); [d.polygon([(q.t[t][0] * w, q.t[t][1] * h) for t in f[2][:3]], fill=255) for f in q.f]; a = np.asarray(im, float); return a[(np.asarray(mask) > 0) & (a[..., 3] > 128)][:, :3].mean(0)


def make(content, out, k):
    src, folder = os.path.join(content, ITEM, k), os.path.join(out, ITEM, k); os.makedirs(folder, exist_ok=True); name = next(f for f in os.listdir(src) if f.lower().endswith('.bmd')); m = bmd.load(os.path.join(src, name)); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; own = 'own' + name[:-4].lower()
    im = mufiles.read(os.path.join(src, next(f for f in os.listdir(src) if f.lower() == q.file.lower().replace('.tga', '.ozt').replace('.jpg', '.ozj')))).convert('RGBA'); mean = used(im, q); glow = m.meshes[1] if len(m.meshes) > 1 else None
    if k == '004':
        P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); place = lambda p: view(p, SOUL); mufiles.write(front(mufiles.read(os.path.join(src, 'NEWW_R.OZJ')), glow, P, place=place, fade=5), os.path.join(folder, own + '_R.ozj')); glow.file = own + '_R.jpg'
        plan = copy.copy(q); plan.t = [tuple(x) for x in place(np.stack([np.abs(P[:, 0]), P[:, 2]], 1))]; plan.f = [(f[0], f[1], tuple(f[0][:3]), *f[3:]) for f in q.f]; sheets = [Sheet(plan, B, side, wide=SOUL[0][0] / SOUL[0][1], soft=.002, where=lambda c, b, t=t: bool(b & {69, 70, 72, 73}) == t) for side in (1, -1) for t in (False, True)]; [setattr(x, 'tail', i % 2) for i, x in enumerate(sheets)]
    elif k == '005':
        P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); pic, shine = front(im, q, P), front(mufiles.read(os.path.join(src, 'NDW_R.OZJ')), glow, P, fade=5); cuts = [membrane(pic, t, h, r) for t, h, r in ((DRAGON, HEMS[0], view((35, 65))[0]), (LOWER, HEMS[1], view((4 + AWAY, 5))[0]))]; flat = np.stack([np.abs(P[:, 0]), P[:, 2]], 1); n = len(P)
        plan = copy.copy(q); plan.t = [tuple(x) for x in np.concatenate([view(flat), view(flat + [AWAY, 0])])]; plan.f = [(f[0], f[1], tuple(i + n * low(q, f) for i in f[0][:3]), *f[3:]) for f in q.f]; sheets = [Sheet(plan, B, side, wide=SIZE[0] / SIZE[1], soft=.002, where=lambda c, b, t=t: (b <= {14, 73, 74, 76, 77} and not b <= {14}) == t) for side in (1, -1) for t in (False, True)]
        both = Image.fromarray(np.dstack([np.asarray(pic), np.maximum(*[np.asarray(c[0])[..., 3] for c in cuts])]), 'RGBA'); mufiles.write(shine, os.path.join(folder, own + '_R.ozj')); glow.file = own + '_R.jpg'
        for i, x in enumerate(sheets): x.tail = i % 2; x.skin = cuts[i % 2][1]
    else: sheets = [Sheet(q, B, side, CUTS[k]) for side in (1, -1)]
    for x in m.meshes: x.v, x.n, x.t, x.f = [], [], [], []
    for x in sheets: x.im = im; globals()[WINGS[k]](q, B, x, *([glow] if glow else []))
    if glow: trim(glow, mufiles.read(os.path.join(folder, own + '_R.ozj')))
    pic = skin(im) if k == '002' else skin(both, 1) if k == '005' else plumage(mean.mean(), k == '004', mean / mean.mean())
    mufiles.write(pic, os.path.join(folder, own + '.ozt')); q.file = own + '.tga'; bmd.save(m, os.path.join(folder, name)); print(k, [(x.file, len(x.v), len(x.f)) for x in m.meshes], 'mean', mean.round())


WINGS = {'001': 'heaven', '002': 'satan', '004': 'soul', '005': 'dragon'}; CUTS = {'001': (11., 71., 112.), '002': (8., 43., 91.)}      # where the bones turn
if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or WINGS: make(content, out, k)
