"""sparni.py <Content> <drawings> <out>: the dragon wings. Each moves on the bones of one of the game's own (x to its left, y to
its back, z up), so that it opens, folds and beats like that one: the knight's on Wings of Dragon, the wizard's on Wings of Soul, the elf's on
Wings of Spirits. The feathers and the four leaves are those of the drawing 12-sparni-paligs."""
from komplekti import *
from detail import euler_matrix

HIGH = 512                                                                      # px of a painted wing


def unit(v):
    v = np.asarray(v, float)
    return v / max(np.linalg.norm(v), 1e-9)


def frames(line):
    """Along a line in space: (direction, in the plane of the wing, out of it) at each of its points."""
    line = np.array(line, float)
    d = np.gradient(line, axis=0)
    out = []
    for v in d:
        v = unit(v)
        deep = unit(np.array([0, 1., 0]) - v[1] * v)
        out.append((v, np.cross(v, deep), deep))
    return out


def curve(points, n):
    """n points on a smooth line through the given ones."""
    p = np.array(points, float)
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]
    m = np.gradient(p, s, axis=0)
    out = []
    for x in np.linspace(0, s[-1], n):
        i = min(np.searchsorted(s, x, 'right') - 1, len(s) - 2)
        h = s[i + 1] - s[i]
        t = (x - s[i]) / h
        out.append((2 * t ** 3 - 3 * t ** 2 + 1) * p[i] + (t ** 3 - 2 * t ** 2 + t) * h * m[i] + (3 * t ** 2 - 2 * t ** 3) * p[i + 1] + (t ** 3 - t ** 2) * h * m[i + 1])
    return np.array(out)


def spar(line, radii, patch=LACQUER, claw=0., deep=1., sides=6):
    """A tapering bone; claw: the share at its end that is a metal claw."""
    s, n = Shape(), len(line)
    r = np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(radii)), radii)
    rows = []
    for p, (_, side, back), k in zip(line, frames(line), r):
        rows.append([p + k * (np.cos(a) * side + np.sin(a) * deep * back) for a in np.arange(sides) * 2 * np.pi / sides])
    for i in range(n - 1):
        b = METAL if claw and i / (n - 1) >= 1 - claw - 1e-6 else patch
        s.skin(rows[i:i + 2], [[box(b, .1 + .8 * abs(2 * j / sides - 1), .1 + .8 * k / n if b is METAL else (.18 * k) % .8) for j in range(sides)] for k in (i, i + .98)])
    s.face(rows[0], [box(patch, .5, .5)] * sides)
    return outward(s)


def feather(line, wide, thick, back=.45):
    """A blade along a line, one edge sharp and one ridge on each side, in the picture of the long horn."""
    s, n = Shape(), len(line)
    rows, spots = [], []
    for i, (p, (_, side, deep)) in enumerate(zip(line, frames(line))):
        t = i / (n - 1)
        w = wide * np.interp(t, [0, .18, .5, .8, 1], [.45, .9, 1, .62, .0])
        k = thick * np.interp(t, [0, .2, 1], [.7, 1, 0])
        rows.append([p + side * w * back, p + deep * k, p - side * w * (1 - back), p - deep * k])
        A, B = along(HORN[0], .04 + t * .95), along(HORN[1], .04 + t * .95)
        M = A + (B - A) * .45
        spots.append([M + (A - M) * .9, M, M + (B - M) * .9, M])
    s.skin(rows, spots)
    s.face(rows[0], spots[0])
    return outward(s)


def web(rows, place):
    """A skin seen from both sides; place(point) -> its spot on the painted wing."""
    s = Shape()
    for a, b in zip(rows[:-1], rows[1:]):
        for j in range(len(a) - 1):
            q = [a[j], b[j], b[j + 1], a[j + 1]]
            t = [place(p) for p in q]
            s.face(q, t)
            s.face(q[::-1], t[::-1])
    return s


def thorn(at, way, length, wide, bend=0.):
    """A metal-tipped horn from a point along a direction."""
    y = unit(way)
    x = unit(np.cross(y, [0, 1., 0]) if abs(y[1]) < .9 else [1., 0, 0])
    return spike(length, wide, wide * .75, bend, 5, LACQUER, METAL, .45).moved(np.stack([np.cross(y, x), y, x], 1), at)


class Paint:
    """A wing painted as seen from behind: x from 0 outwards, z upwards. Its skin is smooth, from the dark at the bone to the bright edge."""
    def __init__(self, stuff, x, low, high):
        self.stuff, self.x, self.low, self.high = stuff, x, low, high
        v, u = np.mgrid[0:HIGH, 0:HIGH] + .5
        self.X, self.Z = u / HIGH * x, high - v / HIGH * (high - low)
        self.c = stuff.skin(np.full(self.X.shape, .4))

    def place(self, p):
        return [abs(p[0]) / self.x * HIGH, (self.high - p[2]) / (self.high - self.low) * HIGH]

    def far(self, line):
        """-> how far each spot is from a line, and where along it (0..1) the nearest point is."""
        q = np.array(line, float)[:, [0, -1]]
        length = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
        best, where = np.full(self.X.shape, 1e9), np.zeros(self.X.shape)
        for i in range(len(q) - 1):
            d = q[i + 1] - q[i]
            t = (((self.X - q[i][0]) * d[0] + (self.Z - q[i][1]) * d[1]) / max(d @ d, 1e-9)).clip(0, 1)
            h = np.hypot(self.X - q[i][0] - t * d[0], self.Z - q[i][1] - t * d[1])
            m = h < best
            best, where = np.where(m, h, best), np.where(m, (length[i] + t * (length[i + 1] - length[i])) / length[-1], where)
        return best, where

    def shade(self, k):
        self.c = self.c * np.asarray(k)[..., None]

    def lay(self, mask, colour):
        self.c = self.c * (1 - mask[..., None]) + colour * mask[..., None]

    def vein(self, line, wide, end=.3, strength=1.):
        """A raised metal line that thins out, with a dark groove around it."""
        d, t = self.far(line)
        w = wide * (1 - (1 - end) * t)
        self.shade(1 - .35 * strength * np.exp(-(d / (w * 2.4)) ** 2))
        self.lay(strength * smooth(d, w * 1.1, w * .7), self.stuff.trim(.86 - .34 * (d / w).clip(0, 1)))

    def save(self, path):
        Image.fromarray((np.clip(self.c, 0, 1) * 255).astype(np.uint8)).save(path)


def moving(m, key):
    """The bones of a model at a key of its first action."""
    out = []
    for b in m.bones:
        here = euler_matrix(b.act[0][0][key], b.act[0][1][key]) if not b.dummy and b.act and b.act[0][0] else np.eye(4)
        out.append(out[b.parent] @ here if not b.dummy and 0 <= b.parent < len(out) else here)
    return np.array(out)


def spread(points, n):
    """n of the points, far from each other."""
    points = np.array(points)
    took = [points[0]]
    far = np.linalg.norm(points - took[0], axis=1)
    while len(took) < n:
        took.append(points[far.argmax()])
        far = np.minimum(far, np.linalg.norm(points - took[-1], axis=1))
    return took


def rigged(content, base, out, name, parts, joints=68, soft=26., lines=()):
    """parts: [(shape of one side, picture, hold)] -> both sides of a wing that moves like the game's own. A corner of a .bmd hangs on one
    bone only, so that a large smooth wing would break at the few bones of the old one: it gets many small joints instead, each led by all
    the old corners around it. A stiff part with a point to hold has a joint of its own there. Corners near a point of the `lines`
    go with that point, so that a round bone stays round."""
    m = bmd.load(glob.glob(os.path.join(content, 'item', base + '.bmd'))[0])
    poses = [moving(m, k) for k in range(m.actions[0].keys)]
    node = np.array([v[0] for q in m.meshes for v in q.v])
    old = np.array([poses[0][v[0]][:3] @ [*v[2:5], 1] for q in m.meshes for v in q.v])
    turns = [np.array([pose @ np.linalg.inv(rest) for pose, rest in zip(at, poses[0])]) for at in poses]
    m.meshes, m.bones, m.actions = [], m.bones[:1], m.actions[:1]
    m.bones[0].act = m.bones[0].act[:1]
    flip = np.diag([-1., 1, 1])

    def joint(c, side):
        """A new bone at c, moving as the old corners near it do on the whole."""
        near = np.linalg.norm((old - c) * [1, .4, 1], axis=1) + 1e6 * ((old[:, 0] > 0) != (side > 0))
        w = np.exp(-((near - near.min()) / soft) ** 2)
        w /= w.sum()
        b = bmd.Record()
        b.dummy, b.name, b.parent, b.act = 0, 'Puki%02d' % len(m.bones), 0, [([], [])]
        for at, root in zip(turns, poses):
            world = np.eye(4)
            u, _, v = np.linalg.svd(np.einsum('n,nij->ij', w, at[node][:, :3, :3]))
            world[:3, :3] = u @ v
            world[:3, 3] = np.einsum('n,nij,j->i', w, at[node][:, :3], [*c, 1])
            r = np.linalg.inv(root[0]) @ world
            b.act[0][0].append(tuple(r[:3, 3]))
            b.act[0][1].append((np.arctan2(r[2, 1], r[2, 2]), np.arcsin(np.clip(-r[2, 0], -1, 1)), np.arctan2(r[1, 0], r[0, 0])))
        m.bones.append(b)
        return len(m.bones) - 1

    centres = np.array(spread(np.concatenate([shape.p for shape, _, hold in parts if hold is None]).reshape(-1, 3), joints))
    first = {side: [joint(c * [side, 1, 1], side) for c in centres][0] for side in (1, -1)}
    faces = {}
    for shape, picture, hold in parts:
        for side in (1, -1):
            stiff = None if hold is None else joint(np.array(hold) * [side, 1, 1], side)
            one = shape if side > 0 else shape.moved(flip)
            faces.setdefault(picture, []).extend((p, t, side, stiff, n) for p, t, n in zip(one.p, one.t, shaded(one)))
    bones = moving(m, 0)
    knots = np.concatenate(lines) if len(lines) else np.full((1, 3), 1e9)

    def led(c, side):
        far = np.linalg.norm(knots * [side, 1, 1] - c, axis=1)
        c = knots[far.argmin()] * [side, 1, 1] if far.min() < 7 else c
        return first[side] + int(np.linalg.norm(centres * [side, 1, 1] - c, axis=1).argmin())
    for (file, size), all_of_it in faces.items():
        q = bmd.Record()
        q.tex, q.file, q.f = len(m.meshes), file, []
        points, normals, spots = {}, {}, {}
        for p, t, side, stiff, around in all_of_it:
            k, l = [], []
            for c, n in zip(p, around):
                b = stiff if stiff is not None else led(c, side)
                R, o = bones[b][:3, :3], bones[b][:3, 3]
                k.append(points.setdefault((b, 0, *np.round(R.T @ (c - o), 3)), len(points)))
                l.append(normals.setdefault((b, 0, *np.round(R.T @ n, 3), 0, 0), len(normals)))
            s = [spots.setdefault((round(x / size[0], 5), round(y / size[1], 5)), len(spots)) for x, y in t]
            q.f.append((tuple(k), tuple(l), tuple(s), b''))
        q.v, q.n, q.t = list(points), list(normals), list(spots)
        m.meshes.append(q)
    m.name = name
    bmd.save(m, os.path.join(out, name + '.bmd'))
    print(name, sum(len(q.f) for q in m.meshes), 'bones', len(m.bones))


def knight(content, stuff, out):
    """Skin of scales between long finger bones, with claws."""
    PAGE, file = (stuff.look.file + '.jpg', SIZE), 'ownsparnskarotajs'
    root, elbow, wrist = (4, 13, 6), (25, 21, 40), (39, 34, 90)
    arm = curve([root, (13, 16, 20), elbow, (33, 28, 66), wrist], 9)
    tips = [(134, 20, 168), (152, 31, 104), (134, 33, 50), (96, 29, 12), (50, 20, -10)]
    bows = [(0, 20), (0, 14), (0, 9), (0, 5), (0, 3)]
    fingers = []
    for i, (tip, (_, up)) in enumerate(zip(tips, bows)):
        a, b = np.array(wrist, float), np.array(tip, float)
        if i == 4:
            a = np.array(elbow, float)
        mid = (a + b) / 2 + [0, 3, up]
        fingers.append(curve([a, mid, b], 9))
    paint = Paint(stuff, 156., -78., 176.)
    s, skin = Shape(), Shape()
    s.add(spar(arm, (5.6, 4.8, 5.8), FIELD))
    for i, f in enumerate(fingers):
        s.add(spar(f, (3.3, 2.7, 1.9, .3), claw=.26, sides=5))
    lines = [f[:8] for f in fingers]                                            # the skin ends before the claw
    pairs = [(lines[0], lines[1], .30), (lines[1], lines[2], .27), (lines[2], lines[3], .25), (lines[3], lines[4], .22), (lines[4], np.array([along(arm, x) for x in np.linspace(.5, 0, 8)]), .16)]
    for a, b, bite in pairs:
        rows = []
        for t in np.linspace(0, 1, 6):
            cut = 1 - bite * np.sin(np.pi * t)
            line = [along(a, x * cut) * (1 - t) + along(b, x * cut) * t + [0, 5 * np.sin(np.pi * t) * x, 0] for x in np.linspace(0, 1, 5)]
            rows.append(line)
        skin.add(web(rows, paint.place))
    # the small wing under it
    low = [curve([root, (34, 8, -26), (52, -8, -70)], 7), curve([root, (46, 12, -8), (82, 4, -36)], 7)]
    for f in low:
        s.add(spar(f, (3., 2., .3), claw=.3, sides=5))
    rows = []
    for t in np.linspace(0, 1, 5):
        cut = .86 * (1 - .26 * np.sin(np.pi * t))
        rows.append([along(low[1], x * cut) * (1 - t) + along(low[0], x * cut) * t + [0, 3 * np.sin(np.pi * t) * x, 0] for x in np.linspace(0, 1, 4)])
    skin.add(web(rows, paint.place))
    # claws and thorns
    s.add(thorn(wrist, (-.35, 0, 1), 34, 4.4, -9)).add(thorn(wrist, (.30, -.1, 1), 22, 3.2, 5))
    s.add(thorn(elbow, (-1, .2, .55), 17, 3.2, 4)).add(thorn(arm[6], (-1, .2, .7), 13, 2.6, 3)).add(thorn(arm[2], (-1, .3, .6), 11, 2.4, 3))
    for x, l in ((.22, 13), (.40, 11), (.57, 9)):
        s.add(thorn(along(fingers[0], x), (-.45, 0, 1), l, 2.1, 3))
    # its picture: brighter towards the edge, folds from the wrist, metal veins
    near = np.min([paint.far(f)[0] for f in fingers + low + [arm]], 0)
    r = np.hypot(paint.X - wrist[0], paint.Z - wrist[2])
    a = np.arctan2(paint.Z - wrist[2], paint.X - wrist[0])
    level = .10 + .72 * smooth(r, 14, 112) + .07 * np.sin(a * 40) * smooth(r, 18, 60)
    level = np.where(paint.Z < 4, np.maximum(level, .20 + .6 * smooth(-paint.Z, 0, 56)), level)
    paint.c = stuff.skin(np.clip(level, 0, 1))
    paint.shade(.62 + .42 * smooth(near, 0, 9))
    for a, b, bite in pairs[:4]:
        line = np.array([along(a, x) * .5 + along(b, x) * .5 for x in np.linspace(.12, .90 * (1 - bite), 6)])
        paint.vein(line, 1.7, .4, .9)
    paint.save(os.path.join(out, file + '.png'))
    rigged(content, '12-wings/005/Wing06', out, 'WingPuki01', [(s, PAGE, None), (skin, (file + '.jpg', (HIGH, HIGH)), None)], lines=[arm, *fingers, *low])


def wizard(content, stuff, out):
    """The wing of the drawing: an arched bone and long blades hanging from it, glowing at their roots."""
    PAGE, EMBER = (stuff.look.file + '.jpg', SIZE), (stuff.look.embers + '.jpg', (64, 64))
    arm = curve([(4, 15, -4), (18, 15, 22), (32, 15, 58), (50, 14, 92), (76, 12, 108), (108, 9, 104), (142, 5, 82), (164, 1, 48)], 21)
    s, glow, blades = Shape(), Shape(), []
    s.add(spar(arm, (4.6, 5.0, 5.4, 4.6, 3.4, .4), claw=.12, deep=.8, patch=FIELD))
    n = 11
    for layer, (first, last, long, wide, deep) in enumerate(((.08, .94, 1., 17., 2.2), (.12, .90, .58, 15., -2.4))):
        for i in range(n):
            t = i / (n - 1)
            p = along(arm, first + (last - first) * t)
            down = np.radians(np.interp(t, [0, .35, .7, 1], [-116, -78, -58, -44]))          # the way the blade hangs
            length = long * np.interp(t, [0, .2, .45, .75, 1], [44, 70, 96, 92, 54])
            d = np.array([np.cos(down), -.05, np.sin(down)])
            bow = np.array([-d[2], 0, d[0]]) * length * .09
            line = curve([p + [0, deep, 0], p + d * length * .5 + bow + [0, deep * 1.6, 0], p + d * length + [0, deep * 1.2, 0]], 7)
            blades.append((feather(line, wide * np.interp(t, [0, .3, .8, 1], [.72, 1, 1, .7]), 1.5), PAGE, line[1]))
    for x, l in ((.34, 15), (.43, 21), (.52, 17), (.61, 13), (.70, 10)):
        i = int(x * 20)
        s.add(thorn(along(arm, x), frames(arm)[i][1] * (1 if frames(arm)[i][1][2] > 0 else -1) + [-.35, 0, .25], l, l * .17, l * .16))
    for side in (-1, 1):                                                        # a band of embers between the bone and the blades
        line = [along(arm, x) + [0, side * 4.6, -5.5] for x in np.linspace(.12, .9, 12)]
        for i in range(11):
            f = lambda k, h: [np.array(line[k]) + [0, 0, h], [64 * (.08 + .5 * abs(k / 5.5 - 1)), 32 - h * 5.2]]
            q = [f(i, -6), f(i + 1, -6), f(i + 1, 6), f(i, 6)]
            glow.face([a for a, _ in q], [b for _, b in q])
            glow.face([a for a, _ in q[::-1]], [b for _, b in q[::-1]])
    rigged(content, '12-wings/004/Wing05', out, 'WingPuki02', [(s, PAGE, None), (glow, EMBER, None)] + blades, 40, lines=[arm])


def elf(content, stuff, out):
    """Four long fins and two short ones, thin bright skin in a frame: smooth above, cut out below like the fin of a dragon."""
    PAGE, file = (stuff.look.file + '.jpg', SIZE), 'ownsparnselfa'
    paint = Paint(stuff, 176., -142., 152.)
    s, skin = Shape(), Shape()
    fins = [((9, 21, 6), (92, 19, 66), (172, 16, 104), 46, 1.), ((8, 21, -10), (60, 20, -66), (120, 17, -136), 34, .9), ((9, 21, 26), (24, 20, 74), (62, 17, 146), 21, .8)]
    far = np.full(paint.X.shape, 1e9)
    painted = []
    for a, m, b, wide, k in fins:
        mid = curve([a, m, b], 17)
        F = frames(mid)
        t = np.linspace(0, 1, 17)
        up = wide * np.interp(t, [0, .12, .35, .6, .85, 1], [.05, .26, .42, .42, .2, 0])
        down = wide * np.interp(t, [0, .12, .35, .6, .85, 1], [.05, .32, .66, .74, .42, 0]) * (1 - .34 * abs(np.sin(np.pi * 4 * t)) * smooth(t, .1, .3))
        top = np.array([p + f[1] * (w if f[1][2] > 0 else -w) for p, f, w in zip(mid, F, up)])
        low = np.array([p - f[1] * (w if f[1][2] > 0 else -w) for p, f, w in zip(mid, F, down)])
        skin.add(web([top, (top + mid) / 2 + [0, 2.2, 0], mid, (low + mid) / 2 + [0, 2.2, 0], low], paint.place))
        for line, radii in ((top, (2.6 * k, 3.0 * k, 2.4 * k, .3)), (low, (1.8 * k, 2.0 * k, 1.6 * k, .3)), (mid, (2.4 * k, 1.6 * k, .8 * k, .2))):
            s.add(spar(line, radii, METAL, sides=5))
        for x in (.52, .64, .76):                                               # thorns on the outer edge
            i = int(round(x * 16))
            s.add(thorn(along(top, x), top[i] - mid[i] + (mid[-1] - mid[0]) * .25, 13 * k, 2. * k, 2))
        painted.append((mid, top, low))
        far = np.minimum(far, np.minimum(paint.far(top)[0], paint.far(low)[0]))
    level = np.full(paint.X.shape, .2)
    for mid, top, low in painted[::-1]:                                         # from the root to the tip, brighter towards the edges
        d, t = paint.far(mid)
        level = np.where(d < 34, .10 + .74 * t + .014 * d, level)
    paint.c = stuff.skin(np.clip(level, 0, 1))
    paint.shade(.66 + .38 * smooth(far, 0, 8))
    for mid, top, low in painted:
        for edge, reach in ((top, (.62,)), (low, (.5, .75))):                   # veins from the root to the points of the edge
            for x in reach:
                paint.vein([along(mid, .06), along(mid, x * .62) * .62 + along(edge, x * .62) * .38, along(edge, x)], 1.3, .5, .85)
    paint.save(os.path.join(out, file + '.png'))
    rigged(content, '12-wings/003/Wing04', out, 'WingPuki03', [(s, PAGE, None), (skin, (file + '.jpg', (HIGH, HIGH)), None)], soft=44., lines=[line for three in painted for line in three])


if __name__ == '__main__':
    from lapa import ember
    content, drawings, out = sys.argv[1:4]
    os.makedirs(out, exist_ok=True)
    for name, look in LOOKS.items():
        s = Stuff(drawings, look)
        page(s, os.path.join(out, look.file + '.png'))
        ember(s, os.path.join(out, look.embers + '.png'))
        globals()[name](content, s, out)
