"""arpuse.py <model.bmd ...>: the last check of a finished model: every opaque face must look where its light comes from.

The game does not draw the back of a face (only pictures with holes, .tga, are drawn from both sides).  A face wound the wrong way is a hole in the game, though
previews show it.  Without --fix it only tells the share of such faces, with --fix it turns them
(--only=picture: in that part alone).
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, apali
unit = detail.unit


def faces(q, B):
    P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); N = np.array([B[v[0]][:3, :3] @ v[2:5] for v in q.n]); F, G = (np.array([f[k][:3] for f in q.f]) for k in (0, 1)); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); return P, (g * N[G].sum(1)).sum(1), np.linalg.norm(g, axis=1)


def turn(q, B):
    """Turns the faces to the side of their light.  A piece that is wound all one way, but has light from both sides, is turned as a whole and gets new light."""
    P, s, _ = faces(q, B); num = {id(f): k for k, f in enumerate(q.f)}; new = list(q.f); n = list(q.n); whole = 0
    for fs in apali.pieces(q, P):
        ks = [num[id(f)] for f in fs]; F = np.array([f[0][:3] for f in fs]); X = P[F] - P[F].reshape(-1, 3).mean(0); g = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); v = (g * X.mean(1)).sum(1) / 6; flip = s[ks] < 0
        if flip.any() and len(fs) >= 30 and abs(v.sum()) > 1.1 * abs(v @ np.where(flip, -1, 1)):
            flip[:] = v.sum() < 0; g = g * np.sign(v.sum()); at = {}; whole += 1
            for f, w in zip(F, g):
                for i in f: k = tuple(P[i].round(1)); at[k] = at.get(k, 0) + w
            for k, f in zip(ks, F):
                ids = []
                for i in f: b = q.v[i][0]; n.append((b, 0, *(B[b][:3, :3].T @ unit(at[tuple(P[i].round(1))] + 1e-12)), 0, 0)); ids.append(len(n) - 1)
                new[k] = (new[k][0], tuple(ids), *new[k][2:])
        for k, w in zip(ks, flip):
            if w: new[k] = tuple(tuple(x[:3][::-1]) for x in new[k][:3]) + tuple(new[k][3:])
    used = sorted({j for f in new for j in f[1]}); to = {j: i for i, j in enumerate(used)}; q.n = [n[j] for j in used]; q.f = [(f[0], tuple(to[j] for j in f[1]), *f[2:]) for f in new]; return whole


if __name__ == '__main__':
    fix = '--fix' in sys.argv
    only = [a[7:] for a in sys.argv if a.startswith('--only=')]
    for p in (a for a in sys.argv[1:] if not a.startswith('--')):
        m = bmd.load(p); B = [np.array(b) for b in detail.pose(m)]; tell = []
        for q in m.meshes:
            if not q.f or q.file.lower().endswith('.tga'): continue
            _, s, a = faces(q, B); tell.append(f'{q.file} {100 * a[s < 0].sum() / a.sum():.0f}%')
            if fix and (not only or q.file.rsplit('.', 1)[0] in only): tell.append(f'turned as a whole: {turn(q, B)}')
        if fix: bmd.save(m, p)
        print(os.path.basename(p), tell)
