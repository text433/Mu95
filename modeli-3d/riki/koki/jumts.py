"""jumts.py <Content> <out Content>: the shingle roofs of Lorencia (HouseWall05, HouseWall06, House04).

The roof was a flat plane with a picture of shingles.  Now every shingle of that picture is a real one:
it lies exactly where it is in the picture and keeps its own part of it, so the colours and the seams
between the pieces of the house stay the game's own.  Its lower end is thick and stands over the row
below, a little uneven, some have slipped, and on the corners of the roof lie bent cap shingles.
The boards of the terrace lie as single boards.  No new pictures.
"""
import os, sys
import numpy as np
from shapely.geometry import Polygon, box
from shapely.ops import unary_union
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, muri
from ozols import MAP, find
rg = np.random.default_rng(5)
# the shingles of tile_wood03 and the boards of tile_wood02, in parts of 620 of the picture: (top, bottom, the seams between them)
SHINGLES = [(-9, 83, (46, 140, 312, 420, 512, 617)), (87, 215, (3, 157, 245, 390, 472, 556)), (218, 346, (85, 188, 260, 384, 479, 576)),
            (349, 475, (54, 155, 254, 415, 563, 620)), (481, 609, (46, 164, 280, 334, 494, 588))]
BOARDS = [(110, 248), (249, 424), (428, 594), (595, 729)]
PX = 1 / 620.
OTHER = {(2, 5): (2, 2), (0, 1): (3, 3)}        # two shingles of the sharper picture have a grid on them: they get the wood of another one


def groups(m, B, name):
    """Flat pieces of a picture: outline in the picture, and the plane it lies on."""
    out = []
    for q in m.meshes:
        if not q.file.lower().startswith(name): continue
        P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); T = np.array(q.t, float)
        for number, f in enumerate(q.f):
            p, t = P[list(f[0])], T[list(f[2])][:, :2]; A = np.c_[t, np.ones(3)]
            if abs(np.linalg.det(A)) < 1e-5: continue
            M = np.linalg.solve(A, p); n = np.cross(p[1] - p[0], p[2] - p[0]); n /= np.linalg.norm(n); near = np.array(q.n[f[1][0]][2:5]); near = B[q.v[f[0][0]][0]][:3, :3] @ near
            if n @ near < 0: n = -n
            for g in out:
                if g['q'] is q and np.abs(g['M'] - M).max() < 4 and g['n'] @ n > .999: g['t'].append(Polygon(t)); g['faces'].append(number); break
            else: out.append(dict(q=q, M=M, n=n, t=[Polygon(t)], faces=[number], bone=q.v[f[0][0]][0]))
    for g in out: g['shape'] = unary_union([t.buffer(1e-4, join_style=2) for t in g['t']]).buffer(-1e-4, join_style=2).simplify(1e-3)
    return out


class Roof:
    def __init__(self, q, B): self.q, self.B = q, B

    def point(self, bone, p, n, uv):
        R, o = self.B[bone][:3, :3], self.B[bone][:3, 3]; q = self.q
        q.v.append((bone, 0, *(R.T @ (np.asarray(p) - o)))); q.n.append((bone, 0, *(R.T @ detail.unit(np.asarray(n))), 0, 0)); q.t.append(tuple(uv)); return len(q.v) - 1, len(q.n) - 1, len(q.t) - 1

    def face(self, pts, normals, uvs, bone):
        k = [self.point(bone, p, n, t) for p, n, t in zip(pts, normals, uvs)]
        for a in range(1, len(k) - 1):
            t = (k[0], k[a], k[a + 1]); c = np.cross(pts[a] - pts[0], pts[a + 1] - pts[0])
            if np.linalg.norm(c) < .05: continue
            t = t if c @ np.mean(normals, 0) > 0 else t[::-1]; self.q.f.append((*zip(*t), b''))

    def plate(self, g, shape, height, moved, dark, thick, shift=(0, 0)):
        """One shingle or board: shape in the picture, height(u, v) over the plane, moved(u, v) where it really lies."""
        if shape.is_empty or shape.geom_type != 'Polygon' or shape.area < 2e-4: return
        uv = np.array(shape.exterior.coords)[:-1]; n = g['n']; at = lambda t: np.array([*moved(*t), 1]) @ g['M']
        low = np.array([at(t) for t in uv]); h = np.array([height(*t) for t in uv]); top = low + n * h[:, None]
        c = np.zeros(3)
        for a in range(1, len(top) - 1): c += np.cross(top[a] - top[0], top[a + 1] - top[0])
        c = detail.unit(c if c @ n > 0 else -c); self.face(top, [c] * len(top), uv + shift, g['bone']); mid = low.mean(0)
        for a in range(len(uv)):
            b = (a + 1) % len(uv)
            if max(h[a], h[b]) < thick * .3: continue
            out = np.cross(low[b] - low[a], n)
            if out @ ((low[a] + low[b]) / 2 - mid) < 0: out = -out
            da, db = dark(uv[a], uv[b]); self.face(np.array([top[a], top[b], low[b], low[a]]), [detail.unit(out) + .25 * n] * 4, [uv[a], uv[b], db, da], g['bone'])


def under(g, row):
    """What is seen between the shingles: the old plane, all in the dark of the seam between two rows."""
    q = g['q']
    for k in g['faces']:
        f = q.f[k]; t = []
        for i in f[2]: q.t.append((q.t[i][0], row * PX)); t.append(len(q.t) - 1)
        q.f[k] = (f[0], f[1], tuple(t), *f[3:])


def shingles(r, g, thick=5.4, table=None, other=None, seam=347):
    table, other = table or SHINGLES, OTHER if other is None else other
    M, n, S = g['M'], g['n'], g['shape']; u0, v0, u1, v1 = S.bounds; size = np.linalg.norm(M[1])       # units in one height of the picture
    if M[1][2] > 0: print('  upside down'); return 0
    count = 0
    for j in range(int(np.floor(v0)) - 1, int(np.ceil(v1)) + 1):
        for row, (a, b, seams) in enumerate(table):
            for i in range(int(np.floor(u0)) - 1, int(np.ceil(u1)) + 1):
                for k, left in enumerate(seams):
                    right = seams[k + 1] if k + 1 < len(seams) else seams[0] + 620
                    cell = box(i + (left + 3) * PX, j + a * PX, i + (right - 3) * PX, j + b * PX).intersection(S)
                    if cell.is_empty: continue
                    slip = rg.normal(1.5, 1.7) + (rg.uniform(4, 8) if rg.random() < .07 else 0); lift = thick * rg.uniform(.75, 1.25) + (2.2 if rg.random() < .1 else 0); tilt = rg.normal(0, .9); skew = rg.normal(0, .018)
                    cu, top, low = i + (left + right) / 2 * PX, j + a * PX, j + b * PX; wide = (right - left) * PX / 2
                    h = lambda u, v: .35 + max(0, (v - top) / (low - top)) * (lift + tilt * (u - cu) / wide)
                    edge = S.exterior
                    def moved(u, v):
                        from shapely.geometry import Point
                        d = (v - top) / (low - top); on = edge.distance(Point(u, v)) < 2e-3 and v < v1 - .03       # the seams with the next piece stay
                        return (u if on else u + skew * (v - top) * (1 if d > .5 else 0), v + (slip / size * d if d > .5 else 0))
                    gap = low + 2.2 * PX
                    def dark(p, q):
                        flat = abs(p[1] - q[1]) < .01
                        return ((p[0], gap), (q[0], gap)) if flat and p[1] > (top + low) / 2 else ((i + left * PX, p[1]), (i + left * PX, q[1]))
                    o = other.get((row, k)); shift = ((table[o[0]][2][o[1]] - left) * PX, (table[o[0]][0] - a) * PX) if o else (0, 0)
                    [r.plate(g, c, h, moved, dark, thick, shift) for c in muri.convex(cell, S)]; count += 1
    under(g, seam)
    return count


def caps(r, all_, wide=15., long=30., thick=4., table=None):
    """Bent shingles over the sloping corners between two sides of the roof."""
    count = 0
    for x, a in enumerate(all_):
        for b in all_[x + 1:]:
            if a['n'] @ b['n'] > .9: continue
            ends = []
            A = [np.array([*t, 1]) @ a['M'] for t in np.array(a['shape'].exterior.coords)[:-1]]; C = [np.array([*t, 1]) @ b['M'] for t in np.array(b['shape'].exterior.coords)[:-1]]
            ends = [p for p in A if min(np.linalg.norm(p - q) for q in C) < 3]
            if len(ends) != 2: continue
            up, low = sorted(ends, key=lambda p: -p[2]); line = detail.unit(low - up); length = np.linalg.norm(low - up); mid = detail.unit(a['n'] + b['n'])
            side = [detail.unit(np.cross(line, g['n'])) for g in (a, b)]
            side = [s if s @ (-o['n']) < 0 and False else s for s, o in zip(side, (b, a))]
            for k, (s, g, o) in enumerate(zip(side, (a, b), (b, a))):       # away from the corner, along its own side of the roof
                far = np.mean(A if g is a else C, 0) - up
                if s @ far < 0: side[k] = -s
            num = int(round(length / long)); step = length / num
            for k in reversed(range(num)):
                s0 = k * step; s1 = (k + 1) * step + rg.uniform(3, 7); h0, h1 = 1.6, thick * 1.5 + rg.uniform(0, 1.6); row = (table or SHINGLES)[rg.integers(1, 5)]; i = rg.integers(0, len(row[2]) - 1); cu = (row[2][i] + 4) * PX, (row[2][i + 1] - 4) * PX; cv = (row[0] + 5) * PX, (row[1] - 7) * PX; bone = a['bone']; turn = rg.normal(0, 1.2)
                P = lambda s, h: up + line * s + mid * (h * 1.25)
                for z, (g, d) in enumerate(zip((a, b), side)):
                    w = wide * rg.uniform(.9, 1.1) + (turn if z else -turn); e = lambda s, h: up + line * s + d * w + g['n'] * h * .85
                    t0, tm = (cu[0], (cu[0] + cu[1]) / 2) if z else (cu[1], (cu[0] + cu[1]) / 2); nn = detail.unit(g['n'] + mid * .35); nm = detail.unit(g['n'] + mid * 1.2)
                    r.face(np.array([P(s0, h0), P(s1, h1), e(s1, h1), e(s0, h0)]), [nm, nm, nn, nn], [(tm, cv[0]), (tm, cv[1]), (t0, cv[1]), (t0, cv[0])], bone)
                    r.face(np.array([P(s1, h1), e(s1, h1), e(s1, h1 - thick), P(s1, h1 - thick)]), [line + mid * .2] * 4, [(tm, cv[1]), (t0, cv[1]), (t0, (row[1] + 2) * PX), (tm, (row[1] + 2) * PX)], bone)
                    r.face(np.array([e(s0, h0), e(s1, h1), e(s1, h1 - thick), e(s0, h0 - 1.6)]), [d + g['n'] * .2] * 4, [(t0, cv[0]), (t0, cv[1]), (t0 + (.012 if z else -.012) * -1, cv[1]), (t0 + (.012 if z else -.012) * -1, cv[0])], bone)
                count += 1
    return count


def boards(r, g, thick=2.6):
    S = g['shape']; u0, v0, u1, v1 = S.bounds; count = 0
    for j in range(int(np.floor(v0)) - 1, int(np.ceil(v1)) + 1):
        for a, b in BOARDS:
            joint = u0 + (u1 - u0) * rg.uniform(.25, .75); cuts = [(u0 - .01, joint - .002), (joint + .002, u1 + .01)] if rg.random() < .7 else [(u0 - .01, u1 + .01)]
            for l, h_ in cuts:
                cell = box(l, j + (a + 2) * PX, h_, j + (b - 2) * PX).intersection(S)
                if cell.is_empty: continue
                base = thick * rg.uniform(.45, 1.2); tip, roll = rg.normal(0, .5), rg.normal(0, .5); cu, cv = (l + h_) / 2, j + (a + b) / 2 * PX
                h = lambda u, v: max(.5, base + tip * (u - cu) / (u1 - u0) * 2 + roll * (v - cv) / (b - a) / PX * 2)
                [r.plate(g, c, h, lambda u, v: (u, v), lambda p, q: ((p[0], j + b * PX), (q[0], j + b * PX)), 1.) for c in muri.convex(cell, S)]; count += 1
    under(g, 426)
    return count


def make(content, name):
    m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]
    sides = [g for g in groups(m, B, 'tile_wood03') if g['n'][2] > .15]; floor = [g for g in groups(m, B, 'tile_wood02') if g['n'][2] > .97 and g['shape'].area > .8] if name.startswith('HouseWall') else []
    for q in m.meshes: q.v, q.n, q.t, q.f = list(q.v), list(q.n), list(q.t), list(q.f)
    print(name, 'sides', len(sides), 'shingles', [shingles(Roof(g['q'], B), g) for g in sides], 'caps', caps(Roof(sides[0]['q'], B), sides) if name.startswith('HouseWall') else 0, 'boards', [boards(Roof(g['q'], B), g) for g in floor])
    if name == 'House04': print('  walls', muri.add(m, B))
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('HouseWall05', 'HouseWall06', 'House04'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(' ', [(q.file, len(q.v), len(q.f)) for q in m.meshes])
