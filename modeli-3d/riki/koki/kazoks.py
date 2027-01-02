"""kazoks.py <Content> <out Content> [folder...]: fur for the monsters whose fur was only painted on
(the two Yetis, the Bull Fighter and the Agon), and crystals of ice for the Ice Monster.

The model is rounded as in every release (riki/viss/detail.py), then locks of hair are laid on the skin where
the picture shows fur, never on the face, the horns or the claws.  A lock takes its colour from the very place
of the picture it grows from and moves with the bone of that place, so the colours and the movement stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import find
unit = detail.unit
pale = lambda c: (c[..., 2] > c[..., 0] - 6) & (c.min(-1) > 62) & (np.ptp(c, axis=-1) < 75)
hide = lambda c: (c.max(-1) < 175) & (c.min(-1) < 120)
#   folder: model and for each mesh (None = every one): the picture that tells where fur is (None = its own), what colour is fur, places
#   without fur, places with short hair (u0, v0, u1, v1), length, width, distance between locks, how far they stand out, smallest share of the length
YETI = {None: ('13-Yeti/snowman', pale, (), ((.34, .74, .62, 1.), (0, .90, .30, 1.)), 15., 3.5, 6.0, .42, .35)}
BELT, WRIST, FOOT = ((0, .62, 1, 1),), ((0, .70, 1, 1),), ((.2, .88, .8, 1),)
BULL = {'npc_a_05': (None, hide, (), (), 17., 4.2, 6.6, .50, .8), 'npc_a_04': (None, hide, ((0, .3, .1, .8),), (), 9., 3., 6.0, .32, .5),
        'npc_a_01': (None, hide, BELT, (), 10., 3.8, 8.0, .28, .5), 'npc_a_02': (None, hide, BELT, (), 12., 4., 8.0, .34, .5),
        'npc_a_08_01': (None, hide, WRIST, (), 12., 3.6, 7.4, .36, .4), 'npc_a_08_02': (None, hide, WRIST, (), 12., 3.6, 7.4, .36, .4),
        'npc_a_09_01': (None, hide, FOOT, (), 11., 3.8, 8.0, .32, .4), 'npc_a_09_02': (None, hide, FOOT, (), 11., 3.8, 8.0, .32, .4)}
brown = lambda c: (c.max(-1) < 135) & (c[..., 0] - c[..., 2] < 62)
AGON = {None: (None, brown, ((0, .26, 1, .35), (0, .76, .8, .90), (0, .60, .24, 1), (.74, .5, 1, .70)), ((0, .5, 1, .6), (.3, .9, .7, 1)), 13., 3.6, 7.0, .36, .45)}
ICE = {None: (None, lambda c: c.max(-1) > 18, (), (), 25., 4.2, 15., 0, .5, 'ice')}
MONSTERS = {'13-Yeti': ('Monster13', YETI), '14-EliteYeti': ('Monster14', YETI), '01-BullFighter': ('Monster01', BULL), '25-Agon': ('Monster25', AGON), '16-IceMonster': ('Monster16', ICE)}


def picture(folder, name):
    for e in ('.ozj', '.ozt'):
        for f in os.listdir(folder):
            if f.lower() == name.lower() + e: return np.asarray(mufiles.read(os.path.join(folder, f)).convert('RGB'), float)


def locks(q, B, im, colour, bald, short, long, wide, apart, lift, least, way=(0, .25, -1.), seed=3):
    rg = np.random.default_rng(seed); H, W = im.shape[:2]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); N = np.array([unit(B[v[0]][:3, :3] @ np.array(v[2:5])) for v in q.n]); T = np.array([t[:2] for t in q.t]); F = np.array([[x[:3] for x in f[:3]] for f in q.f])
    look = lambda t: im[np.clip((t[..., 1] % 1 * H).astype(int), 0, H - 1), np.clip((t[..., 0] % 1 * W).astype(int), 0, W - 1)]
    inside = lambda t, boxes: np.any([(a <= t[..., 0] % 1) & (t[..., 0] % 1 <= c) & (b <= t[..., 1] % 1) & (t[..., 1] % 1 <= e) for a, b, c, e in boxes], axis=0) if boxes else np.zeros(t.shape[:-1], bool)
    fur = lambda t: colour(look(t)) & ~inside(t, bald)
    tri = P[F[:, 0]]; area = np.linalg.norm(np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]), axis=1) / 2; n = int(area.sum() / apart ** 2 * 14)
    i = rg.choice(len(F), n, p=area / area.sum()); w = rg.dirichlet((1, 1, 1), n); p = (tri[i] * w[..., None]).sum(1); o = unit((N[F[i, 1]] * w[..., None]).sum(1)); t = (T[F[i, 2]] * w[..., None]).sum(1)
    ok = fur(t)
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)): ok &= fur(t + np.array([dx * 2.5 / W, dy * 2.5 / H]) * min(W, 64) / 64)
    bare = p[~fur(t)]; keep = []
    for k in np.flatnonzero(ok):                             # no two locks nearer than that, unless they look away from each other
        if not keep or not ((np.linalg.norm(p[keep] - p[k], axis=1) < apart) & (o[keep] @ o[k] > .2)).any(): keep.append(k)
    def put(k, pts, faces, out):
        bone = q.v[F[i[k], 0][np.argmax(w[k])]][0]; R, c = B[bone][:3, :3], B[bone][:3, 3]; first = len(q.v), len(q.n), len(q.t)
        for x, m, u in pts: q.v.append((bone, 0, *(R.T @ (x - c)))); q.n.append((bone, 0, *(R.T @ unit(m)), 0, 0)); q.t.append((float(u[0]), float(u[1])))
        for f in faces:
            a, b, e = (pts[j][0] for j in f); f = f if np.cross(b - a, e - a) @ (out if len(out) == 3 else sum(pts[j][1] for j in f)) > 0 else f[::-1]; q.f.append(tuple(tuple(x + j for j in f) for x in first) + (b'',))
    if isinstance(way, str):                                # crystals: five sides, a slanted point, every side flat
        keep = [k for k in keep if o[k][2] > .12]
        for k in keep:
            d = unit(o[k] * .8 + np.array([0, .25, .45]) + rg.normal(0, .25, 3)); x = unit(np.cross(d, (.3, .5, .8))); y = np.cross(d, x); L, h = long * rg.uniform(.5, 1.35), wide * rg.uniform(.7, 1.25); a = np.arange(6) / 5 * 2 * np.pi + rg.uniform(0, 1); ring = lambda at, r: p[k] + d * at + (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y) * r
            A, M, Z = ring(-3, h), ring(L * .62, h * 1.08), p[k] + d * L + (x * np.cos(k) + y * np.sin(k)) * h * .5; pts, faces = [], []; A[-1], M[-1] = A[0], M[0]
            for j in range(5): n = np.cos(a[j] + .628) * x + np.sin(a[j] + .628) * y; u = [t[k] + np.array(z) / (W, H) * 5 for z in ((0, 0), (1, 0), (1, 2), (0, 2), (.5, 3))]; b = len(pts); pts += [(A[j], n, u[0]), (A[j + 1], n, u[1]), (M[j + 1], n, u[2]), (M[j], n, u[3]), (M[j], n + d * .9, u[3]), (M[j + 1], n + d * .9, u[2]), (Z, n + d * .9, u[4])]; faces += [(b, b + 1, b + 2), (b, b + 2, b + 3), (b + 4, b + 5, b + 6)]
            put(k, pts, faces, ())
        return len(keep)
    down = np.array(way, float); count = 0
    for k in keep:
        near = np.linalg.norm(bare - p[k], axis=1).min() if len(bare) else 99; d = down + rg.normal(0, .22, 3); d = d - o[k] * (d @ o[k]); flat = np.linalg.norm(d)
        if flat < .25: d = d + np.array([0, .6, 0]) - o[k] * (.6 * o[k][1])
        d = unit(d); side = np.cross(o[k], d); L = long * np.clip(near / 22, least, 1) * rg.uniform(.75, 1.2) * (1 if o[k][2] > -.5 else .6) * (.5 if inside(t[k], short) else 1); half = wide * rg.uniform(.8, 1.15) * (.55 + .45 * L / long)
        tr, uv = tri[i[k]], T[F[i[k], 2]]; M = np.linalg.pinv(np.c_[tr[1] - tr[0], tr[2] - tr[0]]); J = lambda x: t[k] + M @ x @ np.array([uv[1] - uv[0], uv[2] - uv[0]])
        def at(x): u = J(x); return u if fur(u) and np.abs(u - t[k]).max() < .12 else t[k]
        pts = (p[k] - d * L * .22 - o[k] * .4, o[k] - d * .25, at(-d * L * .2)), (p[k] + d * L * .22 - side * half - o[k] * .5, o[k] - side * .75, at(-side * half)), (p[k] + d * L * .22 + side * half - o[k] * .5, o[k] + side * .75, at(side * half)), (p[k] + d * L * .85 + o[k] * L * lift * rg.uniform(.7, 1.2), o[k] + d * .5, at(d * L * .5))
        put(k, pts, ((0, 1, 3), (0, 3, 2)), o[k])
        count += 1
    return count


def make(content, place):
    name, meshes = MONSTERS[place]; folder = os.path.join(content, 'monster', place); m = bmd.load(find(folder, name + '.bmd')); detail.refine(m); B = [np.array(b) for b in detail.pose(m)]; done = []
    for q in m.meshes:
        own = q.file.rsplit('.', 1)[0]; what = meshes.get(own.lower(), meshes.get(None))
        if what: im = picture(os.path.join(content, 'monster', os.path.dirname(what[0])) if what[0] else folder, os.path.basename(what[0]) if what[0] else own); done.append(locks(q, B, im, *what[1:]))
    print(place, 'locks', done); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for place in sys.argv[3:] or MONSTERS:
        m = make(content, place); folder = os.path.join(out, 'monster', place); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, MONSTERS[place][0] + '.bmd')); print(place, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
