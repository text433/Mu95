"""forma.py: faceted pieces in the figure's reference pose (x to its left, y to its back, z up), and how they get into a .bmd."""
import os, sys
import numpy as np
sys.path[:0] = [os.path.dirname(os.path.dirname(os.path.abspath(__file__))), os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'viss')]
import bmd
from detail import pose
from lapa import SIZE, LACQUER, FIELD, METAL, BONE, PLATE, SPLINT, EDGE, guard, outline


def turn(axis, degrees):
    """Rotation about x, y or z."""
    a = np.radians(degrees)
    i, j = {'x': (1, 2), 'y': (2, 0), 'z': (0, 1)}[axis]
    m = np.eye(3)
    m[i, i] = m[j, j] = np.cos(a)
    m[i, j], m[j, i] = -np.sin(a), np.sin(a)
    return m


def along(line, t):
    """The point at t (0..1 of the length) of a polyline."""
    line = np.array(line, float)
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]
    return np.stack([np.interp(np.asarray(t) * s[-1], s, line[:, k]) for k in range(line.shape[1])], -1)


class Shape:
    """Triangles, each with its own corners."""
    def __init__(self):
        self.p, self.t = [], []                             # (n, 3, 3) points, (n, 3, 2) picture px

    def face(self, points, spots):
        for i in range(1, len(points) - 1):
            tri = np.array([points[0], points[i], points[i + 1]], float)
            if np.linalg.norm(np.cross(tri[1] - tri[0], tri[2] - tri[0])) > 1e-6:
                self.p.append(tri)
                self.t.append(np.array([spots[0], spots[i], spots[i + 1]], float))

    def skin(self, rows, spots, closed=True):
        """Faces between rows of points: rows[i][j] beside rows[i][j + 1]."""
        for i in range(len(rows) - 1):
            n = len(rows[i])
            for j in range(n if closed else n - 1):
                k = (j + 1) % n
                self.face([rows[i][j], rows[i + 1][j], rows[i + 1][k], rows[i][k]], [spots[i][j], spots[i + 1][j], spots[i + 1][k], spots[i][k]])

    def add(self, other):
        self.p += [x.copy() for x in other.p]
        self.t += [x.copy() for x in other.t]
        return self

    def moved(self, m=np.eye(3), at=(0, 0, 0), size=1.):
        s = Shape()
        m = np.asarray(m, float) * size
        flip = np.linalg.det(m) < 0
        for p, t in zip(self.p, self.t):
            q = p @ m.T + np.asarray(at, float)
            s.p.append(q[::-1] if flip else q)
            s.t.append(t[::-1] if flip else t.copy())
        return s

    def turned(self):
        s = Shape()
        s.p, s.t = [p[::-1] for p in self.p], [t[::-1] for t in self.t]
        return s

    def mirrored(self):
        return self.moved(np.diag([-1., 1, 1]))

    def both(self):
        return Shape().add(self).add(self.mirrored())

    def __len__(self):
        return len(self.p)


def outward(shape):
    """Turns each face away from the middle of the shape; for a single closed piece."""
    mid = np.mean(np.concatenate(shape.p), 0)
    for i, p in enumerate(shape.p):
        if np.dot(np.cross(p[1] - p[0], p[2] - p[0]), p.mean(0) - mid) < 0:
            shape.p[i], shape.t[i] = p[::-1], shape.t[i][::-1]
    return shape


def closed(shape):
    """The same for a closed skin of one winding, however it bends: turns all its faces at once if they look inwards."""
    P = np.array(shape.p)
    P = P - P.reshape(-1, 3).mean(0)
    return shape if np.einsum('ij,ij->', P[:, 0], np.cross(P[:, 1], P[:, 2])) > 0 else shape.turned()


def box(b, u, v):
    """A spot in a patch of the picture."""
    return [b[0] + 4 + (b[2] - b[0] - 8) * u, b[1] + 4 + (b[3] - b[1] - 8) * v]


def blade(top, bottom, thick, n=7, ridge=.42, tip=1.):
    """A piece of the drawing between its upper and its lower edge, with a ridge along each side.
    In drawing px: x along the drawing, z = -py; the thickness goes to x of the figure."""
    s = Shape()
    ts = np.linspace(0, 1, n) ** .9
    A, B = along(top, ts), along(bottom, ts)
    rows, spots = [], []
    for i, t in enumerate(ts):
        a, b = A[i], B[i]
        m = a + (b - a) * ridge
        w = thick * np.interp(t, [0, .15, .55, 1], [.8, 1, .75, 0])
        if np.linalg.norm(a - b) < 1:
            w = 0
        f = lambda q, off: [off, q[0], -q[1]]
        rows.append([f(a, 0), f(m, w), f(b, 0), f(m, -w)])
        inner = lambda q: m + (q - m) * .93                 # stay inside the drawn edge
        spots.append([inner(a), m, inner(b), m])
    s.skin(rows, spots)
    s.face(rows[0], spots[0])
    return s


def spike(length, wide, thick, bend=0., n=5, patch=LACQUER, tip=METAL, share=.45, flat=1.):
    """A curved horn or claw from the origin along +y, bending up; its far part is of another stuff."""
    s = Shape()
    ts = np.unique(np.r_[np.linspace(0, 1, n), share, share])
    rows = []
    for t in ts:
        c = np.array([0, length * t, bend * t * t])
        k = (1 - t) ** .8
        rows.append([c + [0, 0, wide * k], c + [thick * k, 0, 0], c - [0, 0, wide * k * flat], c - [thick * k, 0, 0]])
    for i in range(len(ts) - 1):
        b = tip if tip and ts[i] >= share - 1e-6 else patch
        v = lambda t: (t - (share if b is tip else 0)) / ((1 - share) if b is tip else share) if tip else t
        s.skin(rows[i:i + 2], [[box(b, u, v(t)) for u in (.05, .5, .95, .5)] for t in ts[i:i + 2]])
    s.face(rows[0], [box(patch, u, 0) for u in (.1, .5, .9, .5)])
    return s


def shell(wide, long, start, end, arc=50., thick=1.1, patch=PLATE, rows=7, cols=4, ridge=.35):
    """A large plate hanging from the origin, its face towards -y. It leaves the origin `start` degrees out of the vertical and
    ends `end` degrees out of it; `arc`: how far each side bends back around the limb."""
    s = Shape()
    form = guard if patch is SPLINT else outline
    fine = np.linspace(0, 1, 61)
    way = np.radians(start + (end - start) * fine)
    c = np.cumsum(np.r_[[[0, 0]], np.stack([-np.sin(way), -np.cos(way)], 1)[:-1] * long / 60], 0)
    R = wide / 2 / np.radians(arc)
    ts, us = np.unique(np.r_[np.linspace(0, 1, rows), .92]), np.linspace(-1, 1, cols + 1)
    face, back, spots = [], [], []
    for t in ts:
        y, z, a = np.interp(t, fine, c[:, 0]), np.interp(t, fine, c[:, 1]), np.interp(t, fine, way)
        out = np.array([0, -np.cos(a), np.sin(a)])
        half = form(t)
        f = lambda u, d: np.array([R * np.sin(u * half * wide / 2 / R), y, z]) - out * (R * (1 - np.cos(u * half * wide / 2 / R)) + d - ridge * wide * .1 * (1 - abs(u)) * half)
        face.append([f(u, 0) for u in us])
        back.append([f(u * .97, thick) for u in us])
        spots.append([box(patch, .5 + u * half * .495, .004 + .992 * t) for u in us])
    s.skin(face, spots, closed=False)
    s.skin([r[::-1] for r in back], [[box(LACQUER, .5 + u * .4, t * .6) for u in us[::-1]] for t in ts], closed=False)
    round_ = lambda g: [r[0] for r in g] + [r[-1] for r in g[::-1]][1:] + list(g[0][1:-1][::-1])
    a, b = round_(face), round_(back)
    n = len(a)
    rim = Shape()
    rim.skin([a, b], [[box(METAL, .2 + .5 * (i / n), .3) for i in range(n)], [box(METAL, .2 + .5 * (i / n), .8) for i in range(n)]])
    return s.add(outward(rim))


def grained(shape, across=.5):
    """Faces that look up, down, forward or back would show the drawing stretched: they get plain lacquer instead."""
    w, h = LACQUER[2] - LACQUER[0] - 8, LACQUER[3] - LACQUER[1] - 8
    for i, p in enumerate(shape.p):
        n = np.cross(p[1] - p[0], p[2] - p[0])
        n /= np.linalg.norm(n)
        if abs(n[0]) < across:
            q = p[:, :2] if abs(n[2]) > abs(n[1]) else p[:, [0, 2]]
            q = q - q.min(0)
            q = q * min(1, w / max(q[:, 0].max(), 1), h / max(q[:, 1].max(), 1))
            shape.t[i] = q * [1, 1] + [LACQUER[0] + 4, LACQUER[1] + 4] + (np.array([w, h]) - q.max(0)) * [(i * .37) % 1, (i * .61) % 1]
    return shape


HORN = ([(830, 128), (950, 146), (1050, 146), (1150, 110), (1250, 92), (1350, 92), (1458, 120)],
        [(800, 230), (900, 246), (1000, 256), (1150, 236), (1240, 224), (1330, 170), (1458, 122)])


def forged(stations, thick, ridge=.5):
    """A bright blade along -y: stations (y, z of one edge, z of the other)."""
    s, rows, spots = Shape(), [], []
    n = len(stations) - 1
    for i, (y, a, b) in enumerate(stations):
        t = i / n
        w = thick * (1 - t ** 3) if a != b else 0
        m = a + (b - a) * ridge
        rows.append([[0, y, a], [w, y, m], [0, y, b], [-w, y, m]])
        spots.append([box(EDGE, t, .02), box(EDGE, t, .5), box(EDGE, t, .98), box(EDGE, t, .5)])
    s.skin(rows, spots)
    s.face(rows[0], spots[0])
    return closed(s)


def ball(r, at, n=8):
    """A round thing with the whole picture on each half; for glowing orbs."""
    s, rows, spots = Shape(), [], []
    for i in range(5):
        a = np.pi * i / 4
        rows.append([[at[0] + r * np.sin(a) * np.cos(k), at[1] - r * np.cos(a), at[2] + r * np.sin(a) * np.sin(k)] for k in np.arange(n) * 2 * np.pi / n])
        spots.append([[14 + 20 * abs(np.sin(k / 2)), 32 + 14 * np.cos(a)] for k in np.arange(n) * 2 * np.pi / n])
    s.skin(rows, spots)
    return s


# ---- the dragon's head, in drawing px: x of the drawing goes back along +y, up is z
def loft(stations, inside=9):
    """The middle of a head: stations (x, top, bottom, half width)."""
    s, rows, spots = Shape(), [], []
    for x, top, bottom, w in stations:
        h = bottom - top
        side = [(0, -.04), (.42, .07), (.88, .34), (1, .64), (.78, 1.)]
        right = [[w * a, x, -(top + h * b)] for a, b in side]
        left = [[-w * a, x, -(top + h * b)] for a, b in side[::-1]]
        flat = [[x, min(max(top + h * b, top + inside), bottom - inside)] for _, b in side]
        rows.append(right + left[:-1])
        spots.append(flat + flat[::-1][:-1])
    s.skin(rows, spots)
    s.face(rows[0], spots[0])
    s.face(rows[-1][::-1], spots[-1][::-1])
    return grained(s)


def sided(shape, out, lift=0., lean=0., start=0.):
    """A pair of the piece at both sides: moved out by `out`, spreading by `lean` px for each px behind `start`."""
    s = Shape()
    for p, t in zip(shape.p, shape.t):
        q = p.copy()
        q[:, 0] += out + lean * np.maximum(q[:, 1] - start, 0)
        q[:, 2] += lift
        s.p.append(q)
        s.t.append(t)
    return s.both()


def dragon(fine=1., jaw=18., horns=3, wide=1.):
    """-> (head, eyes): nose at y = 0, horns to y = 1450, eyes about y = 685, z = -240; half width about 180."""
    n = lambda k: max(4, int(round(k * fine)))
    s = Shape()
    skull = [(18, 395, 470, 14), (60, 345, 484, 52), (130, 328, 445, 74), (240, 300, 436, 84), (330, 276, 440, 92), (420, 250, 440, 104),
             (508, 215, 436, 124), (560, 170, 425, 150), (640, 120, 410, 178), (760, 84, 405, 192), (880, 70, 420, 182), (1010, 95, 420, 130)]
    if fine < .9:
        skull = [skull[i] for i in (0, 1, 3, 5, 6, 8, 9, 11)]
    s.add(loft([(x, a, b, w * wide) for x, a, b, w in skull]))
    # bronze beak: one ridge over the nose
    beak = blade([(38, 392), (52, 345), (84, 282), (180, 236), (330, 196)], [(40, 394), (92, 380), (150, 352), (246, 336), (330, 198)], 78, n(6), .62)
    s.add(beak)
    for k, x in enumerate((262, 318, 366, 414, 462, 512)[::1 if fine >= .9 else 2]):          # plates along the snout
        top = 290 - (x - 262) * .36
        s.add(blade([(x - 14, top + 46), (x + 12, top + 4), (x + 38, top - 22)], [(x - 10, top + 62), (x + 26, top + 48), (x + 40, top - 18)], 34 + k * 4, 4, .5))
    for k, x in enumerate((560, 640, 730, 820)[::1 if fine >= .9 else 2]):                   # and over the skull
        top = np.interp(x, [560, 640, 760, 880], [160, 108, 74, 60])
        s.add(blade([(x - 20, top + 50), (x + 30, top - 8), (x + 100, top - 40)], [(x - 10, top + 66), (x + 60, top + 40), (x + 104, top - 36)], 46 + k * 5, 4, .5))
    W = 175 * wide
    s.add(sided(blade([(560, 250), (600, 190), (680, 145), (832, 104), (940, 140), (1040, 156)], [(575, 265), (640, 215), (740, 194), (840, 180), (950, 186), (1040, 160)], 46, n(6)), W * .80, 0, .10, 700))  # brow
    if horns > 0:
        s.add(sided(blade([(700, 88), (850, 84), (1000, 74), (1100, 46), (1200, 20), (1330, 10), (1410, 28)], [(700, 150), (870, 112), (1000, 136), (1070, 138), (1150, 110), (1250, 80), (1410, 30)], 36, n(8)), W * .34, 0, .12, 760))
    if horns > 1:
        s.add(sided(blade([(830, 128), (950, 146), (1050, 146), (1150, 110), (1250, 92), (1350, 92), (1458, 120)], [(800, 230), (900, 246), (1000, 256), (1150, 236), (1240, 224), (1330, 170), (1458, 122)], 44, n(8)), W * .72, 0, .30, 800))
    if horns > 2:
        s.add(sided(blade([(690, 345), (800, 290), (900, 268), (1010, 270), (1130, 302), (1290, 342)], [(690, 368), (820, 372), (950, 342), (1080, 398), (1240, 470), (1292, 350)], 40, n(6)), W * .86, 0, .34, 720))
        s.add(sided(blade([(1040, 300), (1110, 280), (1180, 250), (1300, 236)], [(1040, 325), (1110, 306), (1200, 285), (1300, 240)], 22, 4), W * .8, 0, .34, 720))
    s.add(sided(blade([(518, 258), (560, 330), (620, 370), (760, 370), (890, 440)], [(520, 272), (556, 356), (618, 406), (750, 402), (890, 442)], 26, n(6)), W * .92, 0, .06, 520))      # bronze under the eye
    for x, y, l in ((70, 470, 62), (128, 440, 40), (190, 432, 34), (258, 432, 34), (330, 436, 30))[:5 if fine >= .9 else 3]:       # teeth
        tooth = spike(l, 10, 8, 0, 3, BONE, None).moved(turn('x', -90))
        s.add(sided(tooth.moved(at=(0, x, -y + 8)), (38 + x * .16) * wide))
    if jaw is not None:                                                         # the lower jaw, open by `jaw` degrees at (620, 440)
        low = loft([(120, 478, 520, 34), (190, 468, 556, 60), (300, 464, 580, 74), (420, 460, 585, 92), (540, 452, 590, 118), (640, 440, 590, 140)])
        chin = blade([(112, 500), (150, 540), (240, 590), (330, 640)], [(118, 520), (150, 585), (240, 640), (330, 645)], 34, 4)
        low.add(chin)
        for x, l in ((135, 46), (200, 30), (270, 28)):
            low.add(sided(spike(l, 9, 7, 0, 3, BONE, None).moved(turn('x', 90)).moved(at=(0, x, -476)), 40 + x * .10))
        for k, (x, y) in enumerate(((470, 560), (560, 575))):
            low.add(sided(blade([(x - 30, y - 30), (x + 60, y - 10), (x + 150, y + 50)], [(x - 30, y + 20), (x + 60, y + 45), (x + 150, y + 54)], 22, 4), 70 + 22 * k, 0, .2, x))
        for i, p in enumerate(low.p):
            low.p[i] = (p - [0, 640, -440]) @ turn('x', jaw).T * [wide, 1, 1] + [0, 640, -440]
        s.add(low)
    eyes = Shape()
    e = [[0, 632, -275], [0, 748, -275], [0, 748, -205], [0, 632, -205]]
    q = [[0, 64], [64, 64], [64, 0], [0, 0]]
    eyes.face(e, q)
    out = W * .985 + 3
    eyes = sided(eyes, out, 0, .0)
    return s, eyes


# ---- into the game's file
def shaded(shape, crease=44.):
    """The normal of every corner: faces that meet at less than `crease` degrees look like one round surface."""
    P = np.array(shape.p)
    n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])                          # as long as the face is large
    unit = n / np.linalg.norm(n, axis=1, keepdims=True)
    met = {}
    for i, p in enumerate(P):
        for c in p:
            met.setdefault(tuple(np.round(c, 2) + 0.), []).append(i)
    near, out = np.cos(np.radians(crease)), []
    for i, p in enumerate(P):
        row = []
        for c in p:
            k = met[tuple(np.round(c, 2) + 0.)]
            m = n[k][unit[k] @ unit[i] > near].sum(0)
            row.append(m / np.linalg.norm(m))
        out.append(row)
    return np.array(out)


def mesh(shape, bones, choose, file, tex, page):
    """A bmd mesh of the shape. choose(point) -> bone, page = size of the picture in the units of the spots."""
    q = bmd.Record()
    q.tex, q.file, q.v, q.n, q.t, q.f = tex, file, [], [], [], []
    points, normals, spots = {}, {}, {}
    for p, t, n in zip(shape.p, shape.t, shaded(shape)):
        b = choose(p.mean(0))
        R, o = bones[b][:3, :3], bones[b][:3, 3]
        k, m = [], []
        for c in range(3):
            v = tuple(np.round(R.T @ (p[c] - o), 3))
            k.append(points.setdefault((b, 0, *v), len(points)))
            m.append(normals.setdefault((b, 0, *np.round(R.T @ n[c], 3), 0, 0), len(normals)))
        s = [spots.setdefault((round(x / page[0], 5), round(y / page[1], 5)), len(spots)) for x, y in t]
        q.f.append((tuple(k), tuple(m), tuple(s), b''))
    q.v, q.n, q.t = list(points), list(normals), list(spots)
    return q
