"""celms.py <Content> <out Content>: the tree stump (Tree07), the bare birch (Tree06) and the hollow log (Tree08) of Lorencia.

The stump was an eight-cornered block with flat triangles for roots; now the trunk is round and uneven
with ridges of bark, the bark stands a little over the cut wood, and the roots are real roots that go
down into the ground at the places of the old ones.  The birch had five sides and thorns; now the trunk
is round, bends a little and has collars where branches grow, and every thorn is a branch with twigs.
Places, sizes and the game's own pictures of bark stay, so the colours do not change.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from ozols import MAP, find
rg = np.random.default_rng(9)
unit = detail.unit


class Skin:
    """Puts points given in the space of the model into one mesh, all on one bone."""
    def __init__(self, q, B, bone=0): self.q, self.R, self.o, self.bone = q, B[:3, :3], B[:3, 3], bone; q.v, q.n, q.t, q.f = [], [], [], []

    def point(self, p, n, uv):
        q = self.q; q.v.append((self.bone, 0, *(self.R.T @ (np.asarray(p, float) - self.o)))); q.n.append((self.bone, 0, *(self.R.T @ unit(np.asarray(n, float))), 0, 0)); q.t.append((float(uv[0]), float(uv[1]))); return len(q.v) - 1

    def face(self, *k):
        p, n = (np.array([self.R @ v[2:5] for v in (src[i] for i in k)]) for src in (self.q.v, self.q.n)); c = np.cross(p[1] - p[0], p[2] - p[0])
        if np.linalg.norm(c) > 1e-3: self.q.f.append((tuple(k if c @ n.sum(0) > 0 else k[::-1]),) * 3 + (b'',))

    def grid(self, P, T, outward):
        """P[row][column]: a sheet; normals from its own shape, turned outward."""
        P, T = np.asarray(P, float), np.asarray(T, float); a, b = P.shape[:2]; N = np.zeros_like(P)
        closed = np.linalg.norm(P[:, 0] - P[:, -1], axis=1).max() < 1e-6
        for i in range(a):
            for j in range(b):
                l, r = (P[i, (j - 1) % (b - 1)], P[i, (j + 1) % (b - 1)]) if closed else (P[i, max(j - 1, 0)], P[i, min(j + 1, b - 1)])
                n = np.cross(r - l, P[min(i + 1, a - 1), j] - P[max(i - 1, 0), j]); o = outward(i, j, P[i, j]); n = unit(n) if np.linalg.norm(n) > 1e-6 else unit(o); N[i, j] = n if n @ o > 0 else -n
        k = [[self.point(P[i, j], N[i, j], T[i, j]) for j in range(b)] for i in range(a)]
        for i in range(a - 1):
            for j in range(b - 1): self.face(k[i][j], k[i][j + 1], k[i + 1][j + 1]); self.face(k[i][j], k[i + 1][j + 1], k[i + 1][j])

    def limb(self, line, radius, sides, u, v, uneven=0., tip=False, axis=None):
        """A branch or root along a line; u = (from, to) round it, v = (from, to) along it."""
        line = np.asarray(line, float); n = len(line); along = np.gradient(line, axis=0); rows, tex = [], []; side = axis if axis is not None else np.cross(unit(along[0]), (.3, .2, 1) if abs(unit(along[0])[2]) < .9 else (1, 0, 0)); side = unit(side)
        for i in range(n):
            d = unit(along[i]); side = unit(side - d * (side @ d)); other = np.cross(d, side); a = np.arange(sides) / sides * 2 * np.pi; r = radius[i] * (1 + rg.normal(0, uneven, sides)) if uneven else np.full(sides, radius[i])
            ring = line[i] + (np.cos(a) * r)[:, None] * side + (np.sin(a) * r)[:, None] * other; rows.append(np.r_[ring, ring[:1]]); tex.append([(u[0] + (u[1] - u[0]) * k / sides, v[0] + (v[1] - v[0]) * i / (n - 1)) for k in range(sides + 1)])
        self.grid(rows, tex, lambda i, j, p: p - line[i] if radius[i] > 1e-3 else along[i])


def waves(a, parts):
    return sum(h * np.cos(k * a + f) for k, h, f in parts)


def stump(m, B):
    bark = Skin(m.meshes[0], B); c = np.array([3., 8.]); sides = 36; a = np.arange(sides + 1) / sides * 2 * np.pi
    tips = np.array([(-72, -35), (-20, 80), (72, 38), (30, 79), (-67, 43), (24, -75), (-40, -54), (68, -24)], float) - c; where = np.arctan2(tips[:, 1], tips[:, 0]); reach = np.linalg.norm(tips, axis=1)
    near = lambda x: np.exp(-(np.angle(np.exp(1j * (x[:, None] - where[None]))) / .30) ** 2).sum(1)
    shape = waves(a, [(2, 1.2, .4), (3, 1.0, 2.1), (5, .9, 1.)]); ridge = np.array([(0, .9, 1)[k % 3] for k in range(sides)] + [0.]); ridge[:-1] *= rg.uniform(.6, 1.3, sides)
    heights = [-4, 4, 12, 22, 36, 54, 66, 69.3]; flare = [1, .86, .62, .36, .14, .02, 0, 0]; rows, tex = [], []
    for i, h in enumerate(heights):
        r = 43.5 + shape + flare[i] * (4 + 19 * near(a)) + ridge * (4.4 if i < 6 else 2.6) - 2.6 + (np.r_[rg.normal(0, .5, sides), 0]); r[-1] = r[0]; z = h + (waves(a, [(3, .7, 1.), (7, .6, .3), (4, .5, 2.)]) if i >= 6 else 0)
        rows.append(np.c_[c[0] + np.cos(a) * r, c[1] + np.sin(a) * r, np.full(sides + 1, h) + (z - h)]); tex.append([(k / sides, 1 - max(h, 0) / 70.5) for k in range(sides + 1)])
    inner = np.array(rows[-1]); inner[:, :2] = c + (inner[:, :2] - c) * .955; rows.append(inner); tex.append([(k / sides, .06) for k in range(sides + 1)]); low = inner.copy(); low[:, :2] = c + (low[:, :2] - c) * .985; low[:, 2] = 67.9; rows.append(low); tex.append([(k / sides, .10) for k in range(sides + 1)])
    k = len(rows); bark.grid(rows[:k - 1], tex[:k - 1], lambda i, j, p: (p[0] - c[0], p[1] - c[1], 30 if i == k - 2 else 6)); bark.grid(rows[k - 2:], tex[k - 2:], lambda i, j, p: (c[0] - p[0], c[1] - p[1], 20))
    for t, (w, L) in enumerate(zip(where, reach)):       # the roots
        d = np.array([np.cos(w), np.sin(w), 0]); s = np.array([-np.sin(w), np.cos(w), 0]); bend = rg.normal(0, 6); x = np.array([30, 43, 52, 62, 74]) * (L / 74) ** np.array([0, .2, .5, .8, 1]); z = np.array([14, 9, 4, -1, -5]); line = np.array([[*c, 0]] * 5) + d * x[:, None] + s * (bend * np.array([0, 0, .25, .6, 1.]))[:, None] + np.outer(z, (0, 0, 1))
        bark.limb(line, [15, 13.5, 11, 8, 4.2], 8, (t * .27, t * .27 + .3), (.35, 1.), .05, axis=s)
    q = m.meshes[1]; wood = Skin(q, B); rim = [[*c, 67.9]] + []; mid = wood.point((c[0], c[1], 68.6), (0, 0, 1), (.5, .5)); last = None; R = 43.5 + shape - 1.5; ring_rows = []
    for f, h in ((.5, 68.9), (.965, 68.3)): ring_rows.append([wood.point((c[0] + np.cos(x) * r * f, c[1] + np.sin(x) * r * f, h + rg.normal(0, .25)), (np.cos(x) * .12 + rg.normal(0, .05), np.sin(x) * .12 + rg.normal(0, .05), 1), (.5 + .5 * np.cos(x) * f, .5 - .5 * np.sin(x) * f)) for x, r in zip(a, R)])
    for j in range(sides): wood.face(mid, ring_rows[0][j], ring_rows[0][j + 1]); wood.face(ring_rows[0][j], ring_rows[1][j], ring_rows[1][j + 1]); wood.face(ring_rows[0][j], ring_rows[1][j + 1], ring_rows[0][j + 1])


def birch(m, B):
    q = m.meshes[0]; P = np.array([B[:3] @ [*v[2:5], 1] for v in q.v]); T = np.array([t[:2] for t in q.t]); thorns = []
    for k in range(20, len(P)):                             # a thorn: its point and the four places on the trunk after it
        d = np.hypot(*(P[k, :2] - (-2, 2)))
        if d > 14: thorns.append((P[k], P[k + 1:k + 5].mean(0)))
    top = P[:, 2].max(); skin = Skin(q, B); zs = np.array([-4, 14, 40, 110, 180, 250, 320, 390, 460, 530, 600, 665, 730, 780, top]); rad = np.interp(zs, [-4, 14, 53, 400, 700, 780, top], [21, 17.5, 15.2, 11.5, 7, 3.4, .5]); sway = np.array([[1.8 * np.sin(z / 105) + np.interp(z, [0, 53, 400, 700, top], [-2, -2, -5, -5, -5]), 1.6 * np.cos(z / 88) + 1, z] for z in zs]); axis = lambda z: np.array([np.interp(z, zs, sway[:, i]) for i in range(3)]); thick = lambda z: np.interp(z, zs, rad)
    skin.limb(sway, rad, 10, (0, 1), (2.41, -1.41), .035, axis=np.array([1., 0, 0]))
    for tip, root in thorns:
        base = axis(root[2]); d = tip - base; flat = unit(d * (1, 1, 0)); L = np.linalg.norm(d); s = np.linspace(0, 1, 5); r0 = np.clip(L * .055, 2.4, thick(root[2]) * .55)
        bow = L * rg.uniform(.05, .11); line = base + d * s[:, None] - np.array([0, 0, 1]) * (bow * np.sin(s * np.pi))[:, None] + np.cross(flat, (0, 0, 1)) * (rg.normal(0, .035) * L * np.sin(s * np.pi * 1.5))[:, None]; line[0] += flat * thick(root[2]) * .35; u = rg.random()
        skin.limb(line, r0 * np.array([1.5, .86, .62, .36, .05]), 5, (u, u + .35), (0, L / 180), .04)
        for side in (1, -1, 1)[:2 if L < 75 else 3]:         # twigs
            f = rg.uniform(.38, .8); at = line[0] + (line[-1] - line[0]) * f; at = np.array([np.interp(f, s, line[:, i]) for i in range(3)]); w = np.cross(flat, (0, 0, 1)) * side; l = L * rg.uniform(.28, .46) * (1.25 - f); go = unit(d / L * .9 + w * rg.uniform(.45, .8) + np.array([0, 0, rg.uniform(.1, .5)])); e = at + go * l; mid = at + go * l * .5 + np.array([0, 0, -.06 * l])
            skin.limb([at, mid, e], [r0 * .36, r0 * .24, .06], 3, (u, u + .2), (0, l / 180)); 
            if l > 22: g = mid + (unit(go - w * .7 * side * side) * l * .42); skin.limb([mid, g], [r0 * .2, .05], 3, (u, u + .2), (0, l / 360))


def hollow(m, B):
    """The hollow log on the ground (Tree08): round, with ridges, torn ends and a broken bough."""
    q = m.meshes[0]; P = np.array([B[:3] @ [*v[2:5], 1] for v in q.v]); skin = Skin(q, B); sides = 30; a = np.arange(sides + 1) / sides * 2 * np.pi
    ys = np.array([-292, -198, -87, 37, 136, 240.]); mid = np.array([(lambda p: (p.min(0) + p.max(0)) / 2)(P[(np.abs(P[:, 1] - y) < 26) & (P[:, 0] > -58)]) for y in ys]); half = np.array([(lambda p: np.ptp(p, 0) / 2)(P[(np.abs(P[:, 1] - y) < 26) & (P[:, 0] > -58)]) for y in ys])
    at = np.array([-292, -270, -235, -190, -130, -70, 0, 60, 115, 165, 205, 232, 240.]); smooth = lambda v: np.interp(at, ys, v); cx, cz, rx, rz = smooth(mid[:, 0]), smooth(mid[:, 2]), smooth(half[:, 0]), smooth(half[:, 2])
    ridge = np.array([(0, .9, 1)[k % 3] for k in range(sides)] + [0.]); ridge[:-1] *= rg.uniform(.5, 1.3, sides); torn = np.zeros((2, sides + 1))
    for e in (0, 1): torn[e, :-1] = np.repeat(rg.uniform(0, 1, sides // 2), 2) * 20 + rg.uniform(0, 9, sides); torn[e, -1] = torn[e, 0]
    def sheet(thin):
        rows, tex = [], []
        for i, y in enumerate(at):
            k = 1 - thin + .035 * np.cos(2 * a + y / 60) + .02 * np.cos(5 * a - y / 90); f = np.clip((-262 - y) / 30, 0, 1) * -torn[0] + np.clip((y - 210) / 30, 0, 1) * torn[1]
            x, z = cx[i] + np.cos(a) * (rx[i] * k + ridge * 2.4 * (thin == 0)), cz[i] + np.sin(a) * (rz[i] * k + ridge * 2.4 * (thin == 0)); rows.append(np.c_[x, y + f * .9 + (4 if y < 0 else -4) * (abs(y) > 230), z]); tex.append([(j / sides * 1.1, -1.05 + (y + 292) / 532 * 3.1) for j in range(sides + 1)])
        return np.array(rows), np.array(tex)
    out, t = sheet(0); ins, t2 = sheet(.13); axis = lambda i: np.array([cx[min(i, len(at) - 1)], 0, cz[min(i, len(at) - 1)]]); skin.grid(out, t, lambda i, j, p: (p - axis(i)) * (1, 0, 1)); dark = len(q.n); skin.grid(ins[:4], t2[:4], lambda i, j, p: (axis(i) - p) * (1, 0, 1)); skin.grid(ins[-4:], t2[-4:], lambda i, j, p: (axis(len(at) - 4 + i) - p) * (1, 0, 1)); q.n[dark:] = [(n[0], n[1], -n[2], -n[3], -n[4], *n[5:]) for n in q.n[dark:]]       # it is dark inside, as it was
    for e, way in ((0, -1), (-1, 1)): skin.grid([out[e], ins[e]], [t[e], t[e] + (0, .05)], lambda i, j, p: (0, way, 0))
    line = np.array([[-22, -138, 36], [-50, -158, 33], [-76, -182, 29], [-98, -205, 29], [-121, -228, 37.]]); skin.limb(line, [17, 12.5, 10, 8.4, 6.2], 9, (0, .5), (0, .7), .06); skin.limb([line[-1], line[-1] + (-3, -3, .5)], [6.2, .5], 9, (0, .5), (.7, .76), .0)
    g = line[3]; skin.limb([g, g + (-4, -16, 7), g + (-2, -30, 17)], [4, 2.6, .1], 5, (0, .3), (0, .25), .05)


def make(content, name):
    m = bmd.load(find(os.path.join(content, MAP), name + '.bmd')); B = np.array(detail.pose(m)[0]); {'Tree07': stump, 'Tree06': birch, 'Tree08': hollow}[name](m, B); return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]; folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in sys.argv[3:] or ('Tree07', 'Tree06', 'Tree08'):
        m = make(content, name); bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
