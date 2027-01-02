"""pilsmuri.py <Content> <out Content>: the castle walls of Devias (the block Object02, Object16 to Object19, Object34, Object35, Object63, Object64) and the tops of its towers (Object99, Object100).

The joints of the big stones were only painted.  Now every stone stands out of the wall by its own amount, with a worn edge and a dark joint round
it, along the line that the picture has: plain blocks on the light walls, courses with teeth on the dark ones.  The snow on top is a soft heap.
The carved parts (the demons, the braids, the two dragons) stand out as deep as their picture is light and dark.  Sizes and pictures stay.
"""
import os, sys
import numpy as np
from shapely.geometry import Polygon, box
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, jumts, mufiles, muri
from devmajas import PLACE, prism, soften, tiles
from karogs import blur
from ozols import find
unit = detail.unit


def course(j, i0, i1):
    """One course of titel_b04: teeth on both long sides that fit into the courses next to it."""
    line = [p for i in range(i0, i1) for p in ((i, .648), (i + .257, .648), (i + .257, .365), (i + .752, .365), (i + .752, .648))] + [(i1, .648)]
    return Polygon([(u, v + j) for u, v in line] + [(u, v + j + 1) for u, v in line[::-1]])


def soft(r, g, high, rg, cells=8):
    """Snow on a flat top: nothing at the edges, so that it meets what is round it."""
    b = g['shape'].bounds; M, n = g['M'], g['n']; x = np.linspace(0, 1, cells + 1); hill = [(rg.uniform(.25, .75, 2), rg.uniform(.16, .30), rg.uniform(.35, 1)) for _ in range(4)]
    Z = np.array([[high * min(1., sum(h * np.exp(-((u - c[0]) ** 2 + (v - c[1]) ** 2) / s ** 2) for c, s, h in hill)) * np.clip(4 * min(u, 1 - u, v, 1 - v), 0, 1) ** .7 + .15 for u in x] for v in x]); at = lambda u, v: (b[0] + (b[2] - b[0]) * u, b[1] + (b[3] - b[1]) * v)
    P = np.array([[np.array([*at(u, v), 1]) @ M + n * Z[j, i] for i, u in enumerate(x)] for j, v in enumerate(x)]); N = np.cross(np.gradient(P, axis=1), np.gradient(P, axis=0)); N *= np.sign((N @ n).mean()); k = [[r.point(g['bone'], P[j, i], N[j, i], at(u, v)) for i, u in enumerate(x)] for j, v in enumerate(x)]; right = np.cross(P[0, 1] - P[0, 0], P[1, 1] - P[0, 0]) @ n > 0
    for j in range(cells):
        for i in range(cells):
            for t in ((k[j][i], k[j][i + 1], k[j + 1][i + 1]), (k[j][i], k[j + 1][i + 1], k[j + 1][i])): r.q.f.append((*zip(*(t if right else t[::-1])), b''))


def carved(content, q, B, deep, times=3, limit=0, height=None, worn=0, place=PLACE, firm=0, lazy=0):
    """Cuts the edges of a mesh in two (those longer than `limit`), `times` times, and lifts the points: what differs from the plain stone stands
    out, its light parts more, or what `height` tells from the picture (0..1).  `worn` is how far the sharp edges are pressed in, `firm` how much of the lift they do not get.
    With `lazy` an edge is only cut where the lift along it is not straight by more than that (or where it is over four times the limit)."""
    im = mufiles.read(find(os.path.join(content, place), q.file.rsplit('.', 1)[0] + '.OZJ')).convert('RGB').resize((128, 128)); g = lambda r: (lambda x: np.exp(-(x / r) ** 2 / 2) / np.exp(-(x / r) ** 2 / 2).sum())(np.arange(-int(3 * r), int(3 * r) + 1)); wide = lambda a, r: blur(np.pad(a, 24, mode='wrap'), g(r))[24:-24, 24:-24]
    if height: H = deep * height(np.asarray(im, float), wide)
    else: L = np.asarray(im.convert('L'), float); plain = np.median(L); body = np.clip(wide(abs(L - plain), 4.5) / 26 - .35, 0, 1); H = deep * body * (.75 + np.clip(wide(L - plain, 1.3) / 45, -1, 1) * .55)
    def at(t): x, y = t[0] * 128 - .5, t[1] * 128 - .5; a, b = int(np.floor(x)), int(np.floor(y)); f, h = x - a, y - b; z = lambda i, j: H[j % 128, i % 128]; return (z(a, b) * (1 - f) + z(a + 1, b) * f) * (1 - h) + (z(a, b + 1) * (1 - f) + z(a + 1, b + 1) * f) * h
    bone = q.v[0][0]; R, o = B[bone][:3, :3], B[bone][:3, 3]; same, P, faces = {}, [], []
    def weld(p):
        k = tuple(np.round(p, 1))
        if k not in same: same[k] = len(P); P.append(np.array(p))
        return same[k]
    for f in q.f:
        p = [R @ q.v[i][2:5] + o for i in f[0][:3]]; n = np.cross(p[1] - p[0], p[2] - p[0]); way = R @ sum(np.array(q.n[i][2:5]) for i in f[1][:3]); n = n if n @ way > 0 else -n
        if np.linalg.norm(n) > 1e-3: faces.append(([weld(x) for x in p], [np.array(q.t[i][:2], float) for i in f[2][:3]], unit(n), np.linalg.norm(n)))
    N = np.zeros((len(P), 3))
    for v, _, n, a in faces: N[v] += n * a
    N = [unit(n + 1e-9) for n in N]
    for _ in range(times):
        half, new = {}, []
        def mid(a, b, s, t):
            k = (min(a, b), max(a, b))
            if k not in half: far = np.linalg.norm(P[a] - P[b]); half[k] = len(P) if far > limit and (not lazy or far > 4 * limit or max(abs(at(s + (t - s) * w) - at(s) * (1 - w) - at(t) * w) for w in (.25, .5, .75)) > lazy) else None; half[k] is not None and (P.append((P[a] + P[b]) / 2), N.append(unit(N[a] + N[b])))
            return half[k]
        for v, t, n, _ in faces:
            m = [mid(v[i], v[(i + 1) % 3], t[i], t[(i + 1) % 3]) for i in range(3)]; w = [(t[i] + t[(i + 1) % 3]) / 2 for i in range(3)]; k = sum(x is not None for x in m); put = lambda *c: new.append(([x[0] for x in c], [x[1] for x in c], n, 0)); V, E = list(zip(v, t)), list(zip(m, w))
            if k == 0: put(*V)
            elif k == 3: put(V[0], E[0], E[2]); put(E[0], V[1], E[1]); put(E[2], E[1], V[2]); put(*E)
            elif k == 1: i = [x is not None for x in m].index(True); put(V[i], E[i], V[i - 1]); put(E[i], V[(i + 1) % 3], V[i - 1])
            else:
                i = m.index(None); a, b, c = V[i], V[(i + 1) % 3], V[i - 1]; e, f = E[(i + 1) % 3], E[i - 1]; put(f, e, c)           # the edge a-b stays whole, e is on b-c and f on c-a
                if np.linalg.norm(P[a[0]] - P[e[0]]) < np.linalg.norm(P[b[0]] - P[f[0]]): put(a, b, e); put(a, e, f)
                else: put(a, b, f); put(b, e, f)
        faces = new
    count = {}
    for v, *_ in faces:
        for i in range(3): e = tuple(sorted((v[i], v[(i + 1) % 3]))); count[e] = count.get(e, 0) + 1
    edge = np.array([P[i] for e, k in count.items() if k == 1 for i in e]); P = np.array(P); free = np.array([np.clip(np.linalg.norm(edge - p, axis=1).min() / 9, 0, 1) for p in P]) if len(edge) else np.ones(len(P)); h, hits = np.zeros(len(P)), np.zeros(len(P))
    for v, t, *_ in faces:
        for i, x in zip(v, t): h[i] += at(x); hits[i] += 1
    h = h / np.maximum(hits, 1)
    if worn or firm:
        way = [[] for _ in P]; [way[i].append(n) for v, _, n, _ in faces for i in v]; sharp = np.array([min((a @ b for a in w for b in w), default=1) < .7 for w in way]); h = h * (1 - firm * sharp) - worn * sharp
    Q = P + np.array(N) * (h * free)[:, None]; F = []; near = [[] for _ in Q]
    for k, (v, t, n, _) in enumerate(faces): c = np.cross(Q[v[1]] - Q[v[0]], Q[v[2]] - Q[v[0]]); F.append(c if c @ n > 0 else -c); [near[i].append(k) for i in v]
    q.v, q.n, q.t, q.f = [], [], [], []; known = {}
    for k, (v, t, n, _) in enumerate(faces):
        ids = []
        for i, x in zip(v, t):
            m = unit(sum(F[j] for j in near[i] if faces[j][2] @ n > .97) + 1e-9); key = (i, *np.round(m, 2), *np.round(x, 3))
            if key not in known: q.v.append((bone, 0, *(R.T @ (Q[i] - o)))); q.n.append((bone, 0, *(R.T @ m), 0, 0)); q.t.append((float(x[0]), float(x[1]))); known[key] = len(q.v) - 1
            ids.append(known[key])
        c = np.cross(Q[v[1]] - Q[v[0]], Q[v[2]] - Q[v[0]]); q.f.append((tuple(ids if c @ n > 0 else ids[::-1]),) * 3 + (b'',))
    return len(q.f)


CARVED = {'titel_b05': (9., 4), 'titel_b06': (6.5, 3), 'sston': (4.5, 3), 'titel_a04': (4.5, 4), 'titel_a06': (3.5, 4)}

TOPS = 'Object99', 'Object100'


def make(content, name):
    m = bmd.load(find(os.path.join(content, PLACE), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; rg = np.random.default_rng(int(name[-2:])); tell = {}
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    for file in ('titel_a03', 'titel_b04'):
        for g in jumts.groups(m, B, file):
            if min(muri.wide(g)) < 15: continue
            r = jumts.Roof(g['q'], B); soften(g, B); b = g['shape'].bounds; i0, i1, j0, j1 = int(np.floor(b[0])) - 1, int(np.ceil(b[2])) + 1, int(np.floor(b[1])) - 2, int(np.ceil(b[3])) + 1; n = 0
            if file == 'titel_b04':
                for j in range(j0, j1): n += prism(r, g, course(j, i0, i1), (4.4, 2.4)[j % 2], 1.5, flat=.6)
            else:
                for i, j in tiles(g): n += prism(r, g, box(i + .004, j + .004, i + .996, j + .996), np.random.default_rng((i + 50) * 7919 + (j + 50) * 104729).uniform(2.0, 4.6), 1.5, flat=.6)
            tell[file] = tell.get(file, 0) + n
    for file in ('titel_a05', 'titel_b03'):
        for g in jumts.groups(m, B, file):
            b = g['shape'].bounds
            if g['n'][2] > .9 and min(muri.wide(g)) > 55 and g['shape'].area > .95 * (b[2] - b[0]) * (b[3] - b[1]): soft(jumts.Roof(g['q'], B), g, 9., rg); tell['snow'] = tell.get('snow', 0) + 1
    for g in jumts.groups(m, B, 'show_ston01') if name in TOPS else ():
        b = g['shape'].bounds; full = g['shape'].area > .95 * (b[2] - b[0]) * (b[3] - b[1])
        if g['n'][2] > .9 and full and min(muri.wide(g)) > 55: soft(jumts.Roof(g['q'], B), g, 16., rg, 14); tell['snow'] = tell.get('snow', 0) + 1
    for q in m.meshes:
        how = (4.5, 2) if name in TOPS and q.file.lower().startswith('titel') else CARVED.get(q.file.lower().rsplit('.', 1)[0])
        if how: tell[q.file] = carved(content, q, B, *how)
    print(name, tell); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Object02', 'Object16', 'Object17', 'Object18', 'Object19', 'Object34', 'Object35', 'Object63', 'Object64', *TOPS): m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
