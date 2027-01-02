"""pukitis.py <Content> <out Content>: the Budge Dragon of Lorencia (monster/03-BudgeDragon).

Its wings were two flat pieces of paper.  Now a wing has a round arm with a claw, two fingers that hold the
skin, and the skin hangs between them.  The body is rounded as in every release.  Bones, pictures and colours
are the old ones.
"""
import glob, os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail
from celms import Skin
unit = detail.unit
PLACE = 'monster/03-BudgeDragon'


class More(Skin):
    """Adds to a mesh that stays."""
    def __init__(self, q, B): v, n, t, f = list(q.v), list(q.n), list(q.t), list(q.f); Skin.__init__(self, q, B[0]); self.n0 = 0; q.v, q.t, q.f = v, t, f; q.n = n; self.B = B

    def on(self, bone): self.bone, self.R, self.o = bone, self.B[bone][:3, :3], self.B[bone][:3, 3]

    def point(self, p, n, uv): q = self.q; Skin.point(self, p, n, uv); return len(q.v) - 1, len(q.n) - 1, len(q.t) - 1

    def face(self, *k):
        q = self.q; p = [self.B[q.v[i[0]][0]][:3] @ [*q.v[i[0]][2:5], 1] for i in k]; n = sum(self.B[q.n[i[1]][0]][:3, :3] @ np.array(q.n[i[1]][2:5]) for i in k); c = np.cross(p[1] - p[0], p[2] - p[0]); k = k if c @ n > 0 else k[::-1]
        if np.linalg.norm(c) > 1e-4: q.f.append((*(tuple(i[j] for i in k) for j in range(3)), b''))

    def tube(self, line, r, bone, uv, sides=7):
        line = np.array(line, float); along = np.gradient(line, axis=0); a = np.arange(sides + 1) / sides * 2 * np.pi; x = None; rows = []
        for i, (c, d, e) in enumerate(zip(line, along, r)):
            d = unit(d); x = unit(np.cross(d, (.2, 1, .1))) if x is None else unit(x - d * (x @ d)); y = np.cross(d, x); self.on(bone[i]); o = np.cos(a)[:, None] * x + np.sin(a)[:, None] * y; t = i / (len(line) - 1)
            rows.append([self.point(c + o[j] * e, o[j] + d * .15, (uv[0] + (uv[2] - uv[0]) * abs(1 - 2 * j / sides), uv[1] + (uv[3] - uv[1]) * t)) for j in range(sides + 1)])
        for i in range(len(rows) - 1):
            for j in range(sides): self.face(rows[i][j], rows[i][j + 1], rows[i + 1][j + 1]); self.face(rows[i][j], rows[i + 1][j + 1], rows[i + 1][j])

    def claw(self, p, d, r, L, bone, uv, bend=(0, 0, -1), sides=5):
        d = unit(np.array(d, float)); b = np.array(bend, float); self.tube([p - d * L * .15, p + d * L * .35 + b * L * .03, p + d * L * .7 + b * L * .14, p + d * L + b * L * .34], [r, r * .86, r * .5, .05], [bone] * 4, uv, sides)


ARM, HORN = (.795, .03, .83, .19), (.80, .25, .84, .30)


def wing(body, skin, c, bones, e):
    """c: root, elbow, tip, end of the far finger, end of the near finger, skin at the back."""
    A, M, T, T2, F, R = c; root, back, hand = bones; out = unit(np.cross(T - M, F - M)); out = out if out @ (e, 0, .2) > 0 else -out
    body.tube([A - (M - A) * .12, A + (M - A) * .06, M - (M - A) * .04], [3.6, 3.4, 2.7], [root, root, hand], ARM); body.tube([M - (M - A) * .05, M, M + (T - M) * .1, M + (T - M) * .55 + out * 1.2, T - (T - M) * .04, T], [2.6, 3.3, 2.5, 1.9, 1.6, 1.4], [hand] * 6, ARM)
    body.claw(T, unit(T - M) + unit(T - T2) * .5, 1.5, 10, hand, HORN); body.claw(M, unit(M - F) + np.array([0, 0, .4]), 1.7, 9, hand, HORN)
    sag = lambda P, Q, t, h: P * (1 - t) + Q * t + out * h * np.sin(np.pi * t)
    for a, b, r in ((M, F, 1.5), (T, T2, 1.3)): body.tube([sag(a, b, t, 2.2) for t in np.linspace(0, .97, 6)], r * np.array([1, .9, .8, .65, .45, .12]), [hand] * 6, ARM, 5)
    u = [np.array(x) for x in ((.02, .92), (.48, 1.), (.95, .63), (.86, .02), (.5, .23), (.23, .48))]; n = 7; rows = []
    for i in range(n):                                       # between the fingers: bends with them and hangs a little
        s = i / (n - 1); near, far, un, uf = M * (1 - s) + T * s, None, u[1] * (1 - s) + u[2] * s, u[4] * (1 - s) + u[3] * s; row = []
        for j in range(n): t = j / (n - 1); p = sag(M, F, t, 2.2) * (1 - s) + sag(T, T2, t, 2.2) * s - out * 5.5 * np.sin(np.pi * s) * np.sin(np.pi * (.15 + .7 * t)); skin.on(hand); row.append((p, un * (1 - t) + uf * t))
        rows.append(row)
    grid(skin, rows, out, lambda i, j: hand)
    rows = []
    for j in range(5): t = j / 4; rows.append([(A * (1 - t) + R * t - out * 2.5 * np.sin(np.pi * t), u[0] * (1 - t) + u[5] * t), (sag(M, F, t, 2.2), u[1] * (1 - t) + u[4] * t)])
    grid(skin, rows, out, lambda i, j: hand if j else root if i == 0 else back)


def grid(s, rows, out, bone):
    P = np.array([[p for p, _ in r] for r in rows]); k = []
    for i, r in enumerate(rows):
        k.append([])
        for j, (p, uv) in enumerate(r):
            n = np.cross(P[min(i + 1, len(P) - 1), j] - P[max(i - 1, 0), j], P[i, min(j + 1, len(r) - 1)] - P[i, max(j - 1, 0)]); s.on(bone(i, j)); k[-1].append(s.point(p, n if n @ out > 0 else -n, uv))
    for i in range(len(k) - 1):
        for j in range(len(k[0]) - 1): s.face(k[i][j], k[i][j + 1], k[i + 1][j + 1]); s.face(k[i][j], k[i + 1][j + 1], k[i + 1][j])


def make(content):
    path = glob.glob(os.path.join(content, PLACE, '*.bmd'))[0]; m = bmd.load(path); B = [np.array(b) for b in detail.pose(m)]; w = m.meshes[1]; P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in w.v]); by = [v[0] for v in w.v]
    wings = [(P[[2, 3, 5, 4, 0, 1]], (by[2], by[1], by[3]), 1), (P[[7, 9, 11, 10, 6, 8]], (by[7], by[8], by[9]), -1)]; w.v, w.n, w.t, w.f = [], [], [], []; keep = m.meshes.pop(1); detail.refine(m); m.meshes.insert(1, keep); body, skin = More(m.meshes[0], B), More(w, B)
    for c, bones, e in wings: wing(body, skin, c, bones, e)
    return m, os.path.basename(path)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; m, name = make(content); folder = os.path.join(out, PLACE); os.makedirs(folder, exist_ok=True); bmd.save(m, os.path.join(folder, name)); print([(q.file, len(q.v), len(q.f)) for q in m.meshes])
