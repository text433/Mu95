"""lade.py <Content> <out Content>: the treasure chest of Lorencia (TreasureChest01) and the same one in Devias (Object40).

It was three boxes with the boards, the brass and the rivets painted on.  Now every board is a board with worn edges, the brass bands stand over
the wood with a rounded edge, every painted rivet has a head, the lid is round, and the lock has a plate and a case.  Every part is cut out of the
same place of the same picture, so the colours do not change, and the lid still opens on its own bone.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import MAP, find
from celms import Skin
from karogs import through
unit = detail.unit
HIGH = 1.3


class Face:
    """One side of the chest: at(u, v) = the point and the way out for a place of the picture."""
    def __init__(self, skin, at, light): self.s, self.at, self.light = skin, at, light

    def slab(self, u0, u1, v0, v1, h, edge, nu=1, nv=1, low=-1.0, size=(2.0, 2.0)):
        """A raised piece with a rounded edge.  size: how long one unit of the picture is, in the world."""
        eu, ev = edge / size[0], edge / size[1]; U = np.r_[u0, u0 + eu * .3, np.linspace(u0 + eu, u1 - eu, nu + 1), u1 - eu * .3, u1]; V = np.r_[v0, v0 + ev * .3, np.linspace(v0 + ev, v1 - ev, nv + 1), v1 - ev * .3, v1]; a, b = len(V), len(U); lift = lambda i, n: (low, h - edge * .35)[i] if i < 2 else (low, h - edge * .35)[n - 1 - i] if i > n - 3 else h
        ids = np.zeros((a, b), int)
        for i, v in enumerate(V):
            for j, u in enumerate(U):
                p, n = self.at(u, v); du, dv = self.at(u + 1e-3, v)[0] - p, self.at(u, v + 1e-3)[0] - p; k = {0: -1., 1: -.7}.get(j, {b - 1: 1., b - 2: .7}.get(j, 0)), {0: -1., 1: -.7}.get(i, {a - 1: 1., a - 2: .7}.get(i, 0))
                way = unit(n * (.25 if max(map(abs, k)) == 1 else 1) + unit(du) * k[0] + unit(dv) * k[1]); ids[i, j] = self.s.point(p + n * min(lift(i, a), lift(j, b)), way, (min(max(u, u0 + eu * .4), u1 - eu * .4, .992), min(max(v, v0 + ev * .4), v1 - ev * .4)))
        for i in range(a - 1):
            for j in range(b - 1): self.s.face(ids[i, j], ids[i, j + 1], ids[i + 1, j + 1]); self.s.face(ids[i, j], ids[i + 1, j + 1], ids[i + 1, j])

    def rivet(self, u, v, r, size):
        p, n = self.at(u, v); x = unit(self.at(u + 1e-3, v)[0] - p); y = np.cross(n, x); A = np.arange(6) / 6 * 2 * np.pi; rows = []
        for q, h in ((1, 0), (.72, .62)): rows.append([self.s.point(p + n * (HIGH - .1 + h * r) + (x * np.cos(a) + y * np.sin(a)) * r * q, unit((x * np.cos(a) + y * np.sin(a)) * (1.2 - h) + n * (.25 + h)), (u + np.cos(a) * r * q * .8 / size[0], v + np.sin(a) * r * q * .8 / size[1])) for a in A])
        top = self.s.point(p + n * (HIGH - .1 + r * .85), n, (u - .002, v - .003))
        for k in range(6): l = (k + 1) % 6; self.s.face(rows[0][k], rows[0][l], rows[1][l]); self.s.face(rows[0][k], rows[1][l], rows[1][k]); self.s.face(rows[1][k], rows[1][l], top)

    def dots(self, a, b, r, size):
        """The painted rivets on the line from a to b of the picture."""
        if self.light is None: return                        # the picture of Devias has none
        L = self.light; n = 200; line = np.array([a + (np.array(b) - a) * t for t in np.linspace(0, 1, n)]); S = L.shape[0]; val = np.array([min(L[min(max(int(v * S + d), 0), S - 1), min(max(int(u * S + e), 0), S - 1)] for d in (-1, 0, 1) for e in (-1, 0, 1)) for u, v in line]); gap = 8 / S / (np.linalg.norm(np.array(b) - a) / n); order = np.argsort(val); used = []
        for k in order:
            if val[k] > np.median(val) * .86: break
            if 6 < k < n - 6 and all(abs(k - o) > gap for o in used): used.append(k); near = [(L[int(line[k][1] * S + d), min(int(line[k][0] * S + e), S - 1)], d, e) for d in (-1, 0, 1) for e in (-1, 0, 1) if int(line[k][1] * S + d) < S]; _, d, e = min(near); self.rivet((int(line[k][0] * S) + e + .5) / S, (int(line[k][1] * S) + d + .5) / S, r, size)


def make(content, folder, name):
    src = os.path.join(content, folder); m = bmd.load(find(src, name + '.bmd')); B = [np.array(b) for b in detail.pose(m)]; q = m.meshes[0]; old = [(tuple(q.v[i] for i in f[0][:3]), tuple(q.n[i] for i in f[1][:3]), tuple(q.t[i] for i in f[2][:3])) for f in q.f]; L = np.asarray(mufiles.read(find(src, 'treasure_chest.OZJ')).convert('L'), float)
    L = L if name == 'TreasureChest01' else None
    s = Skin(q, B[0]); w = lambda v: B[v[0]][:3] @ [*v[2:5], 1]
    for v, n, t in old:                                      # what stays: the inside, the rim, the bottom of the lid
        P = np.array([w(k) for k in v]); flat = np.ptp(P, 0)
        inside = v[0][0] == 0 and (np.abs(P[:, 0]).max() < 54 or np.ptp(P[:, 2]) < .1); under = v[0][0] == 1 and np.ptp(P[:, 2]) < .1
        if (inside or under) and abs(P[:, 1]).max() < 31: k = len(q.v); q.v += v; q.n += n; q.t += t; q.f.append((tuple(range(k, k + 3)),) * 3 + (b'',))
    def on(b): s.bone, s.R, s.o = b, B[b][:3, :3], B[b][:3, 3]
    x0, x1, y0, y1 = -57.7, 56.8, -29.5, 30.0; on(0)
    side = lambda a, b, n, u0, u1: (lambda u, v: (np.array([*(np.array(a) + (np.array(b) - a) * (u - u0) / (u1 - u0)), 46.4 - 46.3 * (v - .64) / .35]), np.array(n, float)))
    for a, b, n, u0, u1, thick in (((x0, y0), (x1, y0), (0, -1, 0), .44, 1., .035), ((x1, y1), (x0, y1), (0, 1, 0), .44, 1., .035), ((x1, y0), (x1, y1), (1, 0, 0), .2, .44, .036), ((x0, y1), (x0, y0), (-1, 0, 0), .2, .44, .036)):
        f = Face(s, side(a, b, n, u0, u1), L); size = (np.hypot(*(np.array(b) - a)) / (u1 - u0), 46.3 / .35); g = HIGH / size[0]
        for v0, v1 in ((.676, .826), (.826, .966)): f.slab(u0 + thick - .008, u1 - thick + .008, v0, v1, -.1, .8, 5, 1, -1.6, size)
        for c0, c1 in ((u0 - g, u0 + thick), (u1 - thick, u1 + g)): f.slab(c0, c1, .642, .99, HIGH, .8, 1, 1, -1.2, size)
        for v0, v1 in ((.642, .678), (.964, .99)): f.slab(u0 + thick - .002, u1 - thick + .002, v0, v1, HIGH - .15, .8, 4, 1, -1.2, size)
        for u in (u0 + thick / 2, u1 - thick / 2): f.dots((u, .66), (u, .98), 1.0, size)
        for v in (.66, .978): f.dots((u0 + thick, v), (u1 - thick, v), 1.0, size)
    on(1); prof = np.array([(-29.5, 47.5), (-27.6, 60.7), (-20.4, 74.6), (-10.2, 81.6), (.2, 84.1), (10.6, 81.6), (20.8, 74.6), (28.1, 60.7), (30.0, 47.5)]); V = np.array([.63, .58, .53, .46, .39, .32, .25, .20, .15])
    def lid(u, v):
        t = np.interp(-v, -V, np.arange(9)); p, d = through(prof, min(t, 7.999)), through(prof, min(t + .02, 7.999)) - through(prof, max(t - .02, 0)); d = unit(d); return np.array([x0 + (x1 - x0) * (u - .48) / .51, *p]), np.array([0, -d[1], d[0]])
    f = Face(s, lid, L); size = (114.5 / .51, 128 / .48); g = HIGH / size[0]
    for v0, v1 in zip((.19, .27, .35, .43, .51), (.27, .35, .43, .51, .60)): f.slab(.503, .968, v0, v1, -.1, .8, 4, 3, -1.6, size)
    for c0, c1 in ((.48 - g, .512), (.96, .99 + g)): f.slab(c0, c1, .152, .628, HIGH, .8, 1, 18, -1.2, size)
    for v0, v1 in ((.152, .194), (.594, .628)): f.slab(.51, .962, v0, v1, HIGH - .15, .8, 4, 1, -1.2, size)
    for u in (.496, .976): f.dots((u, .17), (u, .61), 1.0, size)
    for v in (.173, .612): f.dots((.512, v), (.96, v), 1.0, size)
    for x, n, turn in ((x1, 1., 0), (x0, -1., 0)):           # the round ends of the lid
        end = lambda u, v, x=x, n=n: (np.array([x, y0 + 59.5 * u / .48, 47.5 + 36.6 * (.28 - v) / .30]), np.array([n, 0, 0])); e = Face(s, end, L); size = (59.5 / .48, 36.6 / .30); T = np.linspace(0, 7.999, 25); arc = np.array([through(prof, t) for t in T]); uv = lambda p: ((p[1] - y0) / 59.5 * .48, .28 - (p[2] - 47.5) / 36.6 * .30); mid = np.array([.25, 58.])
        ring = lambda k, h: [np.array([x + n * h, *(mid + (p - mid) * k)]) for p in arc]; inner = .86
        rows = [(1 + HIGH / 38, HIGH - .5, .5), (.985, HIGH, 0), (inner + .02, HIGH, 0), (inner, HIGH - .5, -.8), (inner, -1.0, -1.)]; ids = []
        for k, h, lean in rows: ids.append([s.point(p, unit([n, *(unit(a - mid) * lean)]), uv([0, *(mid + (a - mid) * min(k, .94))])) for p, a in zip(ring(k, h), arc)])
        for a, b in zip(ids, ids[1:]):
            for j in range(24): s.face(a[j], a[j + 1], b[j + 1]); s.face(a[j], b[j + 1], b[j])
        for c in range(6):                                   # boards that stand, as painted
            a0, a1 = .03 + .42 * c / 6, .03 + .42 * (c + 1) / 6; U = np.linspace(a0, a1, 4); top = [max(np.interp(y0 + 59.5 * u / .48, (mid + (arc - mid) * (inner + .02))[:, 0], (mid + (arc - mid) * (inner + .02))[:, 1]), 52) for u in U]; row = []
            for k, (u, z) in enumerate(zip(U, top)):
                h, lean = (-1., (-.8, .8)[k > 0]) if k in (0, 3) else (-.1, 0); row.append([s.point((x + n * h, y0 + 59.5 * u / .48, zz), unit([n, lean, 0]), uv((0, y0 + 59.5 * u / .48, zz))) for zz in (51, (51 + z) / 2, z)])
            for a, b in zip(row, row[1:]):
                for j in range(2): s.face(a[j], a[j + 1], b[j + 1]); s.face(a[j], b[j + 1], b[j])
        e.slab(-g, .48 + g, .242, .278, HIGH + .1, .8, 4, 1, -1.2, size); e.dots((.03, .26), (.45, .26), 1.0, size)
        for t in np.linspace(.9, 7.1, 9): p = mid + (through(prof, t) - mid) * .93; a, b = uv((0, *p)); e.rivet(a, b, 1.0, size)
    on(0)                                                    # the lock
    front = lambda u, v: (np.array([-6.7 + 11.3 * (u - .01) / .18, -31.2, 48.1 - 17 * (v - .65) / .30]), np.array([0, -1., 0])); k = Face(s, front, L); k.slab(.005, .195, .65, .955, 2.0, 1.0, 1, 1, -4., (11.3 / .18, 17 / .30)); k.slab(.055, .15, .71, .86, 3.1, .7, 1, 1, 1.5, (11.3 / .18, 17 / .30))
    for u, v in ((.055, .70), (.145, .70), (.055, .86), (.145, .86)): p = k.at(u, v)[0]; z = Face(s, lambda a, b, p=p, u=u, v=v: (k.at(a, b)[0] + np.array([0, -.7, 0]), np.array([0, -1., 0])), L); z.rivet(u, v, .9, (11.3 / .18, 17 / .30))
    return m


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for folder, name in ((MAP, 'TreasureChest01'), (os.path.join('map', '02-Devias', 'objects'), 'Object40')):
        os.makedirs(os.path.join(out, folder), exist_ok=True); m = make(content, folder, name); bmd.save(m, os.path.join(out, folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes])
