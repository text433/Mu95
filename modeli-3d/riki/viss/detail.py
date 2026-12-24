"""detail.py <Content> <out> <part>...: game models with rounder, finer shapes, laid out like the Content folder.

The model stays the same: every original point keeps its place, bone and texture spot. Edges
that the original draws as a straight line across a round surface are split, and the new points
go where the surface curves between the original directions (PN triangles). Flat faces, sharp
corners and joints between two bones stay as they were.
"""
import glob, os, sys
from multiprocessing import Pool
import numpy as np
sys.path.insert(1, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import bmd
SHARP = np.cos(np.radians(40))      # faces that meet with directions further apart than this make a corner
RIDGE = np.cos(np.radians(65))      # faces that lean further apart than this make a ridge, as on a blade or a coin
TURN = np.cos(np.radians(60))       # a ridge or an open border that turns less than this at a point is a curve
BULGE = .12                         # the most a new point leaves its edge, as a part of the edge's length or the face's width
ROUND, BOX = np.radians([62, 76])   # how much the surface turns at a point: a six-sided arm is round, a box is not
FLAT = ('item/12-wings/015/ item/14-potions/013/ item/14-potions/014/ item/14-potions/016/ item/14-potions/022/ item/14-potions/025/ '
        'item/14-potions/100/ item/14-potions/101/ '                                    # jewels are cut flat
        'item/14-potions/001/ item/14-potions/002/ item/14-potions/003/ item/14-potions/004/ item/14-potions/005/ '
        'item/14-potions/006/ item/14-potions/008/ item/14-potions/009/ '              # square bottles, some with tight bands
        '/unused/ /_sueltos/').split()                                                  # never shown
FINE = .002                         # not worth a new point, as a part of the model's size
ROUNDS = 2                          # each splits an edge in two
MOST = 6000                         # points in one mesh; the client has room for 15000


def euler_matrix(p, r):
    (cx, cy, cz), (sx, sy, sz) = np.cos(r), np.sin(r)
    m = np.eye(4)
    m[:3, :3] = [[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx],
                 [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx],
                 [-sy, cy * sx, cy * cx]]
    m[:3, 3] = p
    return m


def pose(m):
    """The bones in the first key of the first action, as the game's own reference pose."""
    out = []
    for b in m.bones:
        if b.dummy or not b.act or not b.act[0][0]:
            out.append(np.eye(4))
            continue
        here = euler_matrix(b.act[0][0][0], b.act[0][1][0])
        out.append(out[b.parent] @ here if 0 <= b.parent < len(out) else here)
    return np.array(out or [np.eye(4)])


def unit(v):
    size = np.linalg.norm(v, axis=-1, keepdims=True)
    return np.where(size > 1e-9, v / np.maximum(size, 1e-9), 0)


class Mesh:
    """One mesh of a model in its reference pose, with new points added at the end."""
    def __init__(self, q, bones, size):
        self.q, self.bones, self.size = q, bones, size
        last = len(bones) - 1
        self.node = [min(max(v[0], 0), last) for v in q.v]
        self.p = [bones[b][:3, :3] @ v[2:5] + bones[b][:3, 3] for b, v in zip(self.node, np.array(q.v, float).reshape(-1, 5))]
        self.nnode = [min(max(n[0], 0), last) for n in q.n]
        self.n = [unit(bones[b][:3, :3] @ n[2:5]) for b, n in zip(self.nnode, np.array(q.n, float).reshape(-1, 7))]
        self.t = [tuple(t) for t in q.t]
        self.f = [(f[0][:3], f[1][:3], f[2][:3]) for f in q.f]
        spots = {}
        self.spot = [spots.setdefault(tuple(np.round(p / size, 5)) + (b,), len(spots)) for p, b in zip(self.p, self.node)]

    def curves(self):
        """For every edge between two spots: the offset of its two inner Bezier points from the straight line, or None."""
        sides = {}
        for v, n, _ in self.f:
            if len({self.spot[i] for i in v}) < 3:
                continue
            across = np.cross(self.p[v[1]] - self.p[v[0]], self.p[v[2]] - self.p[v[0]])
            for i in range(3):
                a, b, na, nb = v[i], v[i - 2], n[i], n[i - 2]
                if self.spot[a] > self.spot[b]:
                    a, b, na, nb = b, a, nb, na
                width = np.linalg.norm(across) / max(np.linalg.norm(self.p[a] - self.p[b]), 1e-9)
                sides.setdefault((self.spot[a], self.spot[b]), []).append((a, b, self.n[na], self.n[nb], unit(across), width))
        # open borders and ridges: which spots come before and after
        lines = {key for key, s in sides.items() if len(s) == 1 or len(s) == 2 and np.dot(s[0][4], s[1][4]) < RIDGE}
        border = {}
        for (a, b), s in sides.items():
            if (a, b) in lines:
                border.setdefault(a, []).append(self.p[s[0][1]])
                border.setdefault(b, []).append(self.p[s[0][0]])
        around = {}
        for (a, b), s in sides.items():
            way = unit(self.p[s[0][1]] - self.p[s[0][0]])
            around.setdefault(a, []).append(way)
            around.setdefault(b, []).append(-way)

        def slope(at, way, normal):
            """How much the round surface falls away at the spot, going that way: not more than half its real turn there."""
            falls = -float(np.dot(way, normal))
            back = -unit(way - np.dot(way, normal) * normal)
            best = max(((np.dot(unit(e - np.dot(e, normal) * normal), back), -float(np.dot(e, normal))) for e in around[at]), default=(0, 0))
            if best[0] < .6:
                return falls
            turn = np.arcsin(np.clip(falls, -1, 1)) + np.arcsin(np.clip(best[1], -1, 1))
            if turn * falls <= 0:
                return 0
            most = np.sin(min(abs(turn) / 2 * 1.2, 1.5))
            return np.clip(falls, -most, most) * np.clip((BOX - abs(turn)) / (BOX - ROUND), 0, 1)

        out = {}
        for key, s in sides.items():
            a, b = s[0][:2]
            pa, pb = self.p[a], self.p[b]
            d = pb - pa
            length = np.linalg.norm(d)
            if self.node[a] != self.node[b] or length < 1e-6:
                continue
            ends = []
            for side, way, at, p in ((2, d, key[0], pa), (3, -d, key[1], pb)):
                if key in lines:                                                # along the line, if it runs on smoothly
                    near = border[at]
                    t = unit(near[0] - near[1]) if len(near) == 2 else np.zeros(3)
                    smooth = len(near) == 2 and np.dot(unit(near[0] - p), unit(p - near[1])) > TURN
                    ends.append((np.dot(way, t) * t - way) / 3 if smooth else np.zeros(3))
                    continue
                normals = [x[side] for x in s]
                together = unit(sum(normals))
                if min(np.dot(together, x) for x in normals) > SHARP:
                    ends.append(slope(at, way / length, together) * length * together / 3)      # along the round surface
                elif len(s) == 2:                                               # along the corner
                    t = unit(np.cross(normals[0], normals[1]))
                    ends.append((np.dot(way, t) * t - way) / 3 if abs(np.dot(way, t)) > .6 * length else np.zeros(3))
                else:
                    ends.append(np.zeros(3))
            if np.dot(ends[0], ends[1]) < 0:                                    # one end says hill, the other valley
                continue
            bulge = np.linalg.norm(ends[0] + ends[1]) * 3 / 8
            limit = BULGE * min(length, 1.5 * min(x[5] for x in s))
            if bulge > limit:
                ends = [e * limit / bulge for e in ends]
            most = max(np.linalg.norm(e) for e in ends)
            if most > .25 * length:
                ends = [e * .25 * length / most for e in ends]
            out[key] = ends
        return out

    def refine(self):
        curve = self.curves()
        patches = []
        for v, _, _ in self.f:
            P = [self.p[i] for i in v]
            off = {}
            for i in range(3):
                a, b = i, (i + 1) % 3
                sa, sb = self.spot[v[a]], self.spot[v[b]]
                e = curve.get((min(sa, sb), max(sa, sb)))
                ends = [np.zeros(3)] * 2 if e is None else e if sa < sb else e[::-1]
                off[a, b], off[b, a] = ends[0], ends[1]
            patches.append((P, off, sum(off.values()) / 6 * 1.5))

        def place(face, w):
            """The point of the curved face at the weights w."""
            P, off, middle = patches[face]
            p = w[0] * P[0] + w[1] * P[1] + w[2] * P[2]
            for (a, b), o in off.items():
                p = p + 3 * w[a] ** 2 * w[b] * o
            return p + 6 * w[0] * w[1] * w[2] * middle

        E = np.eye(3)
        work = [(v, n, t, [E[0], E[1], E[2]], i) for i, (v, n, t) in enumerate(self.f)]
        for _ in range(ROUNDS):
            split = {}
            for v, n, t, w, face in work:
                for i in range(3):
                    a, b = i, (i + 1) % 3
                    if self.node[v[a]] != self.node[v[b]]:
                        continue
                    key = (min(self.spot[v[a]], self.spot[v[b]]), max(self.spot[v[a]], self.spot[v[b]]))
                    if key in split:
                        continue
                    p = place(face, (w[a] + w[b]) / 2)
                    away = np.linalg.norm(p - (self.p[v[a]] + self.p[v[b]]) / 2)
                    split[key] = p if away > FINE * self.size else None
            if not any(p is not None for p in split.values()) or len(self.p) + sum(p is not None for p in split.values()) > MOST:
                break
            made, normals, spots, fresh = {}, {}, {}, []
            top = max(self.spot) + 1

            def middle(face, v, n, t, w, a, b):
                key = (min(self.spot[v[a]], self.spot[v[b]]), max(self.spot[v[a]], self.spot[v[b]]))
                p = split.get(key) if self.node[v[a]] == self.node[v[b]] else None
                if p is None:
                    return None
                pair = (min(v[a], v[b]), max(v[a], v[b]))
                if pair not in made:
                    made[pair] = len(self.p)
                    self.p.append(p)
                    self.node.append(self.node[v[a]])
                    self.spot.append(spots.setdefault(key, top + len(spots)))
                pn = (min(n[a], n[b]), max(n[a], n[b]))
                if pn not in normals:
                    both = unit(self.n[n[a]] + self.n[n[b]])
                    normals[pn] = len(self.n)
                    self.n.append(both if both.any() else self.n[n[a]])
                    self.nnode.append(self.nnode[n[a]])
                pt = ('t', min(t[a], t[b]), max(t[a], t[b]))
                if pt not in made:
                    made[pt] = len(self.t)
                    self.t.append(tuple((x + y) / 2 for x, y in zip(self.t[t[a]], self.t[t[b]])))
                return made[pair], normals[pn], made[pt], (w[a] + w[b]) / 2

            for v, n, t, w, face in work:
                corner = [(v[i], n[i], t[i], w[i]) for i in range(3)]
                mid = [middle(face, v, n, t, w, i, (i + 1) % 3) for i in range(3)]
                cut = [i for i in range(3) if mid[i]]
                if not cut:
                    new = [corner]
                elif len(cut) == 3:
                    new = [[corner[0], mid[0], mid[2]], [mid[0], corner[1], mid[1]], [mid[2], mid[1], corner[2]], [mid[0], mid[1], mid[2]]]
                else:
                    i = cut[0] if len(cut) == 1 or cut == [0, 1] or cut == [1, 2] else 2
                    A, B, C = corner[i], corner[(i + 1) % 3], corner[(i + 2) % 3]
                    if len(cut) == 1:
                        new = [[A, mid[i], C], [mid[i], B, C]]
                    else:                       # A-B and B-C are cut: the shorter way across the rest
                        x, y = mid[i], mid[(i + 1) % 3]
                        new = [[x, B, y]]
                        if np.linalg.norm(self.p[x[0]] - self.p[C[0]]) < np.linalg.norm(self.p[A[0]] - self.p[y[0]]):
                            new += [[A, x, C], [x, y, C]]
                        else:
                            new += [[A, x, y], [A, y, C]]
                fresh += [(*zip(*[c[:3] for c in tri]), [c[3] for c in tri], face) for tri in new]
            work = fresh
        self.f = [(v, n, t) for v, n, t, _, _ in work]

    def store(self):
        q, B = self.q, self.bones
        for i in range(len(q.v), len(self.p)):
            b = self.node[i]
            q.v.append((b, 0, *(B[b][:3, :3].T @ (self.p[i] - B[b][:3, 3]))))
        for i in range(len(q.n), len(self.n)):
            b = self.nnode[i]
            q.n.append((b, 0, *(B[b][:3, :3].T @ self.n[i]), 0, 0))
        q.t = list(self.t)
        q.f = [(*f, b'') for f in self.f]


def refine(m):
    """-> (faces before, faces after)"""
    bones = pose(m)
    points = [bones[min(max(v[0], 0), len(bones) - 1)][:3] @ [*v[2:5], 1] for q in m.meshes for v in q.v]
    if not points or any(len(f[0]) != 3 for q in m.meshes for f in q.f):
        return 0, 0
    size = float(np.linalg.norm(np.ptp(points, axis=0))) or 1
    before = sum(len(q.f) for q in m.meshes)
    for q in m.meshes:
        if q.f and q.n and q.t and not q.file.lower().startswith('hide'):
            mesh = Mesh(q, bones, size)
            mesh.refine()
            mesh.store()
    return before, sum(len(q.f) for q in m.meshes)


def work(job):
    path, out = job
    try:
        m = bmd.load(path)
        before, after = refine(m)
    except Exception as e:
        return path, 0, 0, repr(e)
    if after > before:
        os.makedirs(os.path.dirname(out), exist_ok=True)
        bmd.save(m, out)
    return path, before, after, ''


if __name__ == '__main__':
    content, out, *parts = sys.argv[1:]
    jobs = [(p, os.path.join(out, os.path.relpath(p, content))) for part in parts
            for p in sorted(glob.glob(os.path.join(content, part, '**', '*'), recursive=True))
            if p.lower().endswith('.bmd') and not any(f in p.replace(os.sep, '/') for f in FLAT)]
    with Pool() as pool:
        done = pool.map(work, jobs, chunksize=2)
    for path, before, after, error in done:
        if error:
            print('FAILED', path, error)
        elif '-v' in sys.argv or len(done) < 12:
            print(os.path.relpath(path, content), before, '->', after)
    print('%d models, faces %d -> %d' % (len(done), sum(d[1] for d in done), sum(d[2] for d in done)))
