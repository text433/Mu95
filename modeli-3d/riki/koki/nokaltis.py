"""nokaltis.py <Content> <out Content>: the dead trees of Lorencia (Tree03, Tree04, Tree05) and of Noria (Object25, Object29, Object30)
and Devias (Object75).

The trunk and the boughs keep the line of the old model, but they are round and knotty, not five-sided,
and every bare bough now ends in fine twigs.  Places, sizes and the game's own bark stay.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
from ozols import MAP, find
unit = detail.unit
place = lambda name: os.path.join('map', '02-Devias' if name == 'Object75' else '03-Noria', 'objects') if name.startswith('Object') else MAP


def rounded(P, T, F, bark, light=None):
    """Curved triangles (PN) through the same corners; faces as ((points), (pictures)).
    light: the normals of the old model at its corners, they keep the light on the tree as it was."""
    key = {}; same = np.array([key.setdefault(tuple(np.round(p, 1)), len(key)) for p in P]); N = np.zeros((len(key), 3))
    for v, _ in F:
        p = P[list(v)]; n = np.cross(p[1] - p[0], p[2] - p[0])
        for k in range(3):
            a, b = unit(p[(k + 1) % 3] - p[k] + 1e-9), unit(p[(k + 2) % 3] - p[k] + 1e-9); N[same[v[k]]] += unit(n + 1e-12) * np.arccos(np.clip(a @ b, -1, 1))
    N = np.array([unit(n + 1e-9) for n in N]); V, M, X, out, seen = [], [], [], [], {}; shine = N
    if light is not None:
        shine = np.zeros_like(N)
        for s, n in light: shine[same[s]] += n
        shine = np.array([unit(n + 1e-9) for n in shine])
    def put(p, n, t, tag):
        k = (tag, tuple(np.round(t, 3)))
        if k not in seen: seen[k] = len(V); V.append(p); M.append(n); X.append(t)
        return seen[k]
    for v, t in F:
        p, n, u, g = P[list(v)], N[same[list(v)]], T[list(t)], shine[same[list(v)]]; corner = [put(p[k], g[k], u[k], ('c', int(same[v[k]]))) for k in range(3)]; mid = []
        for k in range(3):
            a, b = k, (k + 1) % 3; e = p[b] - p[a]; q = (p[a] + p[b]) / 2 + ((e @ n[b]) * n[b] - (e @ n[a]) * n[a]) / 8 * 1.1; m = unit(n[a] + n[b]); i, j = sorted((int(same[v[a]]), int(same[v[b]])))
            h = np.random.default_rng(i * 977 + j).normal(0, 1); mid.append(put(q + m * h * bark * min(1, np.linalg.norm(e) / 20), unit(g[a] + g[b] + 1e-9), (u[a] + u[b]) / 2, ('e', i, j)))
        for f in ((corner[0], mid[0], mid[2]), (mid[0], corner[1], mid[1]), (mid[2], mid[1], corner[2]), (mid[0], mid[1], mid[2])): out.append(f)
    return np.array(V), np.array(M), np.array(X), out, same, N


def make(content, name):
    m = bmd.load(find(os.path.join(content, place(name)), name + '.bmd')); return m, *wood(m.meshes[0], np.array(detail.pose(m)[0]), name)


def pointed(P, F, short=24):
    """Boughs that were sawn off flat run out to a point, where the twigs can start."""
    key = {}; same = [key.setdefault(tuple(np.round(p, 1)), len(key)) for p in P]; at = {k: P[i] for i, k in enumerate(same)}; near = {k: set() for k in at}
    for v, _ in F:
        for a in v: near[same[a]].update(same[b] for b in v if same[b] != same[a])
    todo, move = set(at), {}
    while todo:
        k = todo.pop(); ring = {k}; stack = [k]
        while stack:
            a = stack.pop(); new = {b for b in near[a] if b not in ring and np.linalg.norm(at[a] - at[b]) < short}; ring |= new; stack += new
        todo -= ring; out = set().union(*(near[a] for a in ring)) - ring; c = np.mean([at[a] for a in ring], 0); r = max(np.linalg.norm(at[a] - c) for a in ring)
        if not 3 <= len(ring) <= 9 or not out or r > short: continue
        d = c - np.array([at[a] for a in out]); way = (d / np.linalg.norm(d, axis=1)[:, None]).mean(0)
        if np.linalg.norm(way) > .9 and way[2] > -.8: move.update({a: c + unit(way) * r * 2 for a in ring})
    return np.array([move.get(k, p) for k, p in zip(same, P)]), [(v, t) for v, t in F if len({(same[a] if same[a] not in move else tuple(move[same[a]])) for a in v}) == 3], len(set(map(tuple, move.values())))


def wood(q, B, name, boughs=14):
    """The trunk and its boughs: one mesh on one bone."""
    rg = np.random.default_rng(sum(map(ord, name)))
    P = np.array([B[:3] @ [*v[2:5], 1] for v in q.v]); T = np.array([t[:2] for t in q.t], float); F = [(f[0][:3], f[2][:3]) for f in q.f]
    if name.startswith('Object'): P, F, _ = pointed(P, F)
    V, N, X, faces, same, out_ = rounded(P, T, F, 1.1, [(v, B[:3, :3] @ q.n[n][2:5]) for f in q.f for v, n in zip(f[0][:3], f[1][:3])])
    near = {}
    for v, _ in F:
        for k in range(3): near.setdefault(int(same[v[k]]), set()).update(int(same[w]) for w in v)
    place = {int(s): p for s, p in zip(same, P)}; tips = []; low = min(p[2] for p in P); low = low if low < -100 else 0           # a tree that lies down
    for k, others in near.items():
        d = np.array([place[k] - place[o] for o in others if o != k]); l = np.linalg.norm(d, axis=1); way = (d / l[:, None]).mean(0)
        if np.linalg.norm(way) > .93 and l.min() > 12 and place[k][2] > low + 40: tips.append((place[k], place[k] - d.mean(0), np.mean([np.linalg.norm(x - x @ unit(way) * unit(way)) for x in d])))
    skin = Skin(q, B); k = [skin.point(p, n, t) for p, n, t in zip(V, N, X)]
    for f in faces: skin.face(*(k[i] for i in f))
    count = 0
    def twig(at, go, away, l, r):
        """A twig that forks once or twice."""
        nonlocal count
        u = rg.random(); bow = np.array([0, 0, l * .10]); mid = at + go * l * .5 + away * l * .06 - bow * .3; end = at + go * l + bow
        skin.limb([at, mid, end], [r, r * .66, .12], 3, (u, u + .2), (0, l / 90)); count += 1
        for k in range(1 + (l > 30)):
            if l < 14: break
            g = unit(go + np.cross(go, away) * (.75, -.75)[k] * rg.uniform(.7, 1.2) + away * rg.uniform(-.1, .4)); p = mid + (end - mid) * k * .45; skin.limb([p, p + g * l * rg.uniform(.34, .5)], [r * .55, .1], 3, (u, u + .2), (0, l / 180)); count += 1
    for tip, root, thick in tips:
        d = tip - root; L = np.linalg.norm(d); d = d / L; w = unit(np.cross(d, (.2, .1, 1))); w2 = np.cross(d, w); turn = rg.uniform(0, 6.28); num = 2 + (L > 35) + (L > 60) + (L > 90)
        for i in range(num):
            f = .22 + .66 * (i + rg.uniform(.1, .9)) / num; a = turn + i * 2.4; away = w * np.cos(a) + w2 * np.sin(a)
            twig(root + d * L * f, unit(d + away * rg.uniform(.6, 1.) + np.array([0, 0, rg.uniform(0, .35)])), away, np.clip(L * rg.uniform(.5, .8) * (1.25 - f), 14, 62 + 6 * max(thick - 4, 0)), np.clip(thick * (1 - f) * .68, .9, max(2.6, thick * .5)))       # thick ends fork, so that they are not horns
    ends = np.array([t[0] for t in tips]).reshape(-1, 3); crown = [k for k in near if place[k][2] > low + (max(p[2] for p in P) - low) * .36 and np.linalg.norm(ends - place[k], axis=1).min(initial=99) > 30]; rg.shuffle(crown); used = []
    for k in crown:                                         # boughs that grow out of the thick limbs
        p = place[k]; n = out_[k]
        if len(used) >= boughs or n[2] < -.25 or any(np.linalg.norm(p - o) < 34 for o in used): continue
        run = max(((place[o] - p) for o in near[k] if o != k), key=np.linalg.norm); run = run if run[2] > 0 else -run; used.append(p); twig(p - n * 2.5, unit(n + unit(run) * .7 + np.array([0, 0, .25])), n, rg.uniform(34, 66), rg.uniform(1.7, 2.7))
    return len(tips), count


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for name in sys.argv[3:] or ('Tree03', 'Tree04', 'Tree05', 'Object25', 'Object29', 'Object30', 'Object75'):
        folder = os.path.join(out, place(name)); os.makedirs(folder, exist_ok=True)
        m, tips, twigs = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes], 'ends', tips, 'twigs', twigs)
