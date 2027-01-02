"""muskuli.py <Content> <out Content> [folder ...]: monsters whose muscles, folds and plates were only painted (MONSTERS), and the hands and feet of the Goblin.

What the picture shows as light and round now stands out, and the dark folds go in.  Every new point stays on the bone of its part and on its place in the
picture, so the movements and the colours do not change; faces that join two bones stay whole, so elbows and knees bend as before.  The Goblin had boxes for
hands and wedges for feet: now it has four fingers and a thumb round the handle of its axe, and toes.
"""
import copy, glob, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from celms import Skin
from karogs import blur
from smede import add
from zimes import smooth
unit = detail.unit


def relief(im, fine, broad, gain):
    """-1..1 over the picture: lighter than the surroundings stands out."""
    L = np.asarray(im.convert('L').resize((256, 256)), float); g = lambda r: (lambda x: np.exp(-(x / r) ** 2 / 2) / np.exp(-(x / r) ** 2 / 2).sum())(np.arange(-int(3 * r), int(3 * r) + 1)); wide = lambda r: blur(np.pad(L, 80, mode='edge'), g(r))[80:-80, 80:-80]
    return np.tanh((wide(fine) - wide(broad)) / gain)


def swell(q, B, H, deep, limit, times, soft=(), sharp=.35, flat=None, tile=False, where=None):
    """Cuts the edges longer than limit (on one bone, or between the bones of `soft`) and moves the points along their normals by deep * H; flat: an edge where H is smaller stays whole; tile: the picture repeats; where: a share of the depth for places."""
    h, w = H.shape
    def at(t): t = t % 1 if tile else t; x, y = np.clip(t[0] * w - .5, 0, w - 1.001), np.clip(t[1] * h - .5, 0, h - 1.001); a, b = int(x), int(y); f, g = x - a, y - b; return (H[b, a] * (1 - f) + H[b, a + 1] * f) * (1 - g) + (H[b + 1, a] * (1 - f) + H[b + 1, a + 1] * f) * g
    P, bone, known, faces = [], [], {}, []
    def weld(p, b):
        k = (b, *np.round(p, 1))
        if k not in known: known[k] = len(P); P.append(p); bone.append(b)
        return known[k]
    for f in q.f:
        v = [weld(B[q.v[i][0]][:3] @ [*q.v[i][2:5], 1], q.v[i][0]) for i in f[0][:3]]; n = np.cross(P[v[1]] - P[v[0]], P[v[2]] - P[v[0]]); way = sum(B[q.n[i][0]][:3, :3] @ q.n[i][2:5] for i in f[1][:3])
        if np.linalg.norm(n) > 1e-4: faces.append((v, [np.array(q.t[i][:2], float) for i in f[2][:3]], 1 if n @ way > 0 else -1))
    for _ in range(times):
        half, new = {}, []
        def mid(a, b, s, t):
            k = (min(a, b), max(a, b))
            if k not in half:
                same = bone[a] == bone[b] or bone[a] in soft and bone[b] in soft
                half[k] = len(P) if same and np.linalg.norm(P[a] - P[b]) > limit and (flat is None or max(abs(at(s * (1 - f) + t * f)) for f in (0, .25, .5, .75, 1)) > flat) else None
                if half[k] is not None: P.append((P[a] + P[b]) / 2); bone.append(bone[k[0]])
            return half[k]
        for v, t, s in faces:
            m = [mid(v[i], v[(i + 1) % 3], t[i], t[(i + 1) % 3]) for i in range(3)]; e = [(t[i] + t[(i + 1) % 3]) / 2 for i in range(3)]; V, E = list(zip(v, t)), list(zip(m, e)); put = lambda *c: new.append(([x[0] for x in c], [x[1] for x in c], s)); k = sum(x is not None for x in m)
            if k == 0: put(*V)
            elif k == 3: put(V[0], E[0], E[2]); put(E[0], V[1], E[1]); put(E[2], E[1], V[2]); put(*E)
            elif k == 1: i = [x is not None for x in m].index(True); put(V[i], E[i], V[i - 1]); put(E[i], V[(i + 1) % 3], V[i - 1])
            else:
                i = m.index(None); a, b, c = V[i], V[(i + 1) % 3], V[i - 1]; x, y = E[(i + 1) % 3], E[i - 1]; put(y, x, c)
                if np.linalg.norm(P[a[0]] - P[x[0]]) < np.linalg.norm(P[b[0]] - P[y[0]]): put(a, b, x); put(a, x, y)
                else: put(a, b, y); put(b, x, y)
        faces = new
    Q = np.array(P); spots = {}; spot = [spots.setdefault(tuple(np.round(p, 1)), len(spots)) for p in P]                                 # the same place on two bones moves together
    def normals():
        F = [s * np.cross(Q[v[1]] - Q[v[0]], Q[v[2]] - Q[v[0]]) for v, _, s in faces]; N = np.zeros((len(spots), 3)); whole = np.zeros(len(spots))
        for (v, *_), n in zip(faces, F):
            for i in range(3): a, b = Q[v[(i + 1) % 3]] - Q[v[i]], Q[v[i - 1]] - Q[v[i]]; w = np.arccos(np.clip(unit(a + 1e-9) @ unit(b + 1e-9), -1, 1)); N[spot[v[i]]] += unit(n + 1e-9) * w; whole[spot[v[i]]] += w
        return F, np.array([unit(n + 1e-9) * (np.linalg.norm(n) > .3 * w) for n, w in zip(N, whole)])      # a sheet with a face on both sides has no outside: it stays where it is
    _, N = normals(); z, k = np.zeros(len(spots)), np.zeros(len(spots))
    for v, t, _ in faces:
        for i, x in zip(v, t): z[spot[i]] += at(x); k[spot[i]] += 1
    z /= np.maximum(k, 1); D = {}
    if where is not None: z *= where(np.array([P[spot.index(s)] for s in range(len(spots))]))
    [D.setdefault(s, []).append(deep.get(b, deep[None])) for s, b in zip(spot, bone)]; Q = Q + np.array([N[s] * min(D[s]) * z[s] for s in spot]); F, N = normals(); near = [[] for _ in spots]
    for j, (v, *_) in enumerate(faces): [near[spot[i]].append(j) for i in v]
    q.v, q.n, q.t, q.f, seen = [], [], [], [], {}; U = [unit(f + 1e-9) for f in F]
    for j, (v, t, s) in enumerate(faces):
        ids = []
        for i, x in zip(v, t):
            n = N[spot[i]]; n = n if n @ U[j] > sharp else unit(sum(F[l] for l in near[spot[i]] if U[l] @ U[j] > .5) + 1e-9); key = (i, *np.round(n, 2), *np.round(x, 3))
            if key not in seen: R, o = B[bone[i]][:3, :3], B[bone[i]][:3, 3]; q.v.append((bone[i], 0, *(R.T @ (Q[i] - o)))); q.n.append((bone[i], 0, *(R.T @ n), 0, 0)); q.t.append((float(x[0]), float(x[1]))); seen[key] = len(q.v) - 1
            ids.append(seen[key])
        q.f.append((tuple(ids if s > 0 else ids[::-1]),) * 3 + (b'',))


# ---- the hands and the feet of the Goblin
def tube(s, pts, r, uv, n=9, sides=7, size=(.02, .02)):
    line = smooth(pts, n); k = np.linspace(0, 1, n); w = np.interp(k * (len(r) - 1), range(len(r)), r); along = np.gradient(line, axis=0); t = np.arange(sides + 1) / sides * 2 * np.pi; rows, tex = [], []; x = unit(np.cross(unit(along[0]), (.3, .2, 1)))
    for p, d, e, f in zip(line, along, w, k): d = unit(d); x = unit(x - d * (x @ d)); y = np.cross(d, x); rows.append(p + np.cos(t)[:, None] * x * e + np.sin(t)[:, None] * y * e); tex.append(np.c_[uv[0] + size[0] * np.cos(t), np.full(len(t), uv[1] + size[1] * (f - .5))])
    s.grid(rows, tex, lambda i, j, p: p - line[i] + (along[i] * .2 if i == n - 1 else 0))


def part(q, B, bone): x = copy.deepcopy(q); return Skin(x, B[bone], bone), x


def goblin_before(q, B):
    """Measures the boxes and makes them smaller, so that they become palms."""
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); hold = []
    for bone, first, second, arm in ((26, (164, 165, 166, 167), (168, 169, 170, 171), 25), (17, (78, 79, 80, 81), (82, 83, 84, 85), 16)):
        a, b = P[list(first)].mean(0), P[list(second)].mean(0); c = (a + b) / 2; h = unit(b - a); up = B[arm][:3, 3] - c; up = unit(up - h * (up @ h)); out = np.cross(h, up); out *= np.sign(out[0] * c[0]); hold.append((bone, c, h, up, out))
        for i in (*first, *second): p = c + (P[i] - c) * .80; R = B[bone]; q.v[i] = (bone, 0, *(R[:3, :3].T @ (p - R[:3, 3])))
    return hold


def goblin_after(q, B, hold):
    for bone, c, h, up, out in hold:
        s, x = part(q, B, bone); at = lambda a, b, l: c + out * a + up * b + h * l
        for k, l in enumerate((-3.7, -1.25, 1.2, 3.55)):
            r = (1.35, 1.5, 1.45, 1.25)[k]; e = (.94, 1., .98, .88)[k]
            tube(s, [at(1.9, 5.4, l * .6), at(3.3 * e, 2.9, l * .85), at(4.0 * e, .5, l), at(3.3 * e, -2.6 * e, l), at(.4, -3.7 * e, l), at(-2.6 * e, -2.6 * e, l), at(-2.9 * e, .2, l)], np.array([.75, .95, 1.22, .98, 1.1, .95, .55]) * r, (.112, .655), 13, 6, (.018, .03))
        tube(s, [at(-.8, 4.8, 2.2), at(-3.1, 3., 4.1), at(-4.1, .5, 4.9), at(-3.9, -1.9, 3.6)], np.array([1.7, 1.75, 1.5, .8]), (.112, .655), 8, 6, (.018, .03)); add(q, x)
    for bone, sign in ((34, 1), (40, -1)):
        s, x = part(q, B, bone); a, b = np.array([17.2, -23., 0]), np.array([28.2, -13.6, 0]); n = np.array([.66, -.75, 0]); m = np.array([sign, 1, 1])
        for k, f in enumerate((.04, .36, .66, .94)):
            r = (2.5, 2.05, 1.9, 1.7)[k]; p = a + (b - a) * f; go = unit(n + (b - a) / 16 * (f - .5) * .7); long = (3.4, 3.1, 2.4, 1.6)[k]
            tube(s, [(p - go * 6 + (0, 0, 3.2)) * m, (p - go * 2.4 + (0, 0, 2.9)) * m, (p + go * long * .4 + (0, 0, r * .95)) * m, (p + go * long + (0, 0, r * .7)) * m], np.array([.8, 1., 1.06, .5]) * r, (.60 + .125 * f, .975), 7, 7, (.014, .03))
            tube(s, [(p + go * (long - 1.2) + (0, 0, r * 1.25)) * m, (p + go * (long + .9) + (0, 0, r * 1.05)) * m, (p + go * (long + 2.6) + (0, 0, .25)) * m], np.array([.75, .62, .05]) * r * .8, (.19, .09), 5, 5, (.004, .004))
        add(q, x)


# folder: how deep (None = on all bones that are not named), how long an edge may stay, how often it is cut, blur of the picture (fine, broad), grey steps for full height, bones of the trunk
MONSTERS = {'20-Goblin': ({None: 1.35, 6: 3.0, 3: 2.1, 4: 2.1, 2: .9, 32: .7, 38: .7}, 5.0, 3, (2.2, 16.), 26., (2, 3, 4)),
            '22-BeetleMonster': ({None: 2.9}, 7., 3, (2.2, 14.), 20., ()), '23-Hunter': ({None: 3.4}, 6., 3, (2., 12.), 22., ()), '24-ForestMonster': ({None: 3.8}, 8., 3, (2., 14.), 26., ()),
            '31-DeathCow': ({None: 4.2}, 8., 3, (2., 14.), 22., ()), '27-Devil': ({None: 2.8}, 7., 3, (2., 12.), 22., ())}


def make(content, what):
    path = glob.glob(os.path.join(content, 'monster', what, 'Monster*.bmd'))[0]; m = bmd.load(path); B = [np.array(b) for b in detail.pose(m)]; deep, limit, times, blurs, gain, soft = MONSTERS[what]; q = m.meshes[0]; folder = os.path.dirname(path)
    hold = goblin_before(q, B) if what == '20-Goblin' else None; detail.refine(m)
    for q in m.meshes:
        base = q.file.rsplit('.', 1)[0].lower(); f = next((x for x in os.listdir(folder) if x.lower() in (base + '.ozj', base + '.ozt')), None)
        if not f: continue
        H = relief(mufiles.read(os.path.join(folder, f)).convert('RGB'), *blurs, gain); swell(q, B, H if hold else np.where(H < 0, H * .4, H), deep, limit, times, soft)      # dark blades and feelers must not get thinner
    if hold: goblin_after(m.meshes[0], B, hold)
    return m, os.path.relpath(path, content)


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for what in sys.argv[3:] or MONSTERS:
        m, name = make(content, what); path = os.path.join(out, name); os.makedirs(os.path.dirname(path), exist_ok=True); bmd.save(m, path); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
