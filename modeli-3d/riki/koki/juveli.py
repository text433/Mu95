"""juveli.py <Content> <out Content> [14-potions/013 ...]: the jewels, cut and with light inside them.

A jewel was 12 to 44 plain faces with a picture of 8 dots.  The shape stays; its edges and points get narrow facets, and each side becomes a low
pyramid of facets.  The picture is worked out, not painted: for each dot a ray goes into the stone, bends, runs from wall to wall and comes out to
the light, as in a real stone.  Colors come from the old picture.
"""
import os, sys
import numpy as np
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image
import bmd, detail, mufiles
from zobeni import put, picture
from ozols import find
unit = detail.unit; N = 512
# mesh, how wide the cut edges and points are (share of the size), slope of the facets on a side, their number, how dark the stone is inside, own name
TABLE = {
    '14-potions/013': [dict(mesh=0, edge=.03, point=.05, tilt=.13, own='ownbless', tone=1.12, deep=.8)],
    '14-potions/014': [dict(mesh=0, edge=.028, point=.045, tilt=.13, own='ownsoul', tone=1.14, deep=.8)],
    '14-potions/016': [dict(mesh=0, edge=.022, point=.03, tilt=.07, own='ownlife', tone=1.3, deep=.9)],
    '12-wings/015': [dict(mesh=0, edge=.025, point=.04, tilt=.1, own='ownchaos', tone=1.12, deep=.8)],
}


def sides(P, F):
    """The flat sides of a closed shape: (normal, distance, the corner points, in order)."""
    g = unit(np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])); mid = P.mean(0); d = (g * P[F[:, 0]]).sum(1); flip = (g @ mid) > d; g[flip] *= -1; d[flip] *= -1; out = []
    for n, e, f in zip(g, d, F):
        for s in out:
            if s[0] @ n > .9995 and abs(s[1] - e) < .05 * np.ptp(P, 0).max() * .2: s[2].update(map(int, f)); break
        else: out.append([n, e, set(map(int, f))])
    return out


def cell(planes):
    """The polygon of each plane on the shape they enclose."""
    A, D = np.array([p[0] for p in planes]), np.array([p[1] for p in planes]); out = []
    for i, (n, d) in enumerate(zip(A, D)):
        x = unit(np.cross(n, (.31, .87, .38))); y = np.cross(n, x); poly = [n * d + (x * a + y * b) * 400 for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        for j in range(len(A)):
            if j == i or not poly: continue
            s = [A[j] @ p - D[j] for p in poly]; new = []
            for p, q, a, b in zip(poly, poly[1:] + poly[:1], s, s[1:] + s[:1]):
                if a <= 1e-9: new.append(p)
                if (a < -1e-9 and b > 1e-9) or (a > 1e-9 and b < -1e-9): new.append(p + (q - p) * a / (a - b))
            poly = new
        out.append(np.array(poly) if len(poly) > 2 else None)
    return A, D, out


def cut(P, F, edge, point, tilt):
    S = sides(P, F); size = np.linalg.norm(np.ptp(P, 0)) / 1.7; mid = (P.min(0) + P.max(0)) / 2; key = [tuple(p) for p in P.round(1)]; planes = []
    for n, d, k in S:                                        # a side: one small flat in its middle, a tilted facet toward each of its edges
        c = np.mean([P[i] for i in k], 0); near = [m for m, e, l in S if m is not n and len({key[i] for i in k} & {key[i] for i in l}) > 1 and m @ n < .9995]
        planes += [(n, n @ c)]; r = min([np.linalg.norm(P[i] - c) for i in k])
        for m in near: way = unit(m - n * (m @ n)); v = unit(n + way * tilt); planes.append((v, v @ (c + way * r * .2)))
    for a, (n, d, k) in enumerate(S):
        for m, e, l in S[a + 1:]:
            both = {key[i] for i in k} & {key[i] for i in l}
            if len(both) > 1 and m @ n < .97: v = unit(n + m); planes.append((v, v @ np.array(next(iter(both))) - size * edge * (.4 + .6 * np.sqrt((1 - m @ n) / 2))))
    for p in sorted(set(key)):
        v = unit(np.sum([n for n, d, k in S if any(key[i] == p for i in k)], 0)); planes.append((v, v @ np.array(p) - size * point))
    low = max((v @ P.T).max() * 0 for v, _ in planes); return cell(planes)


def sky(w):
    """Light from a direction: a bright room from above with two windows, dark below."""
    w = unit(w); a = .12 + .5 * np.clip(w[..., 2] * .5 + .5, 0, 1) ** 1.5
    for d, s, k in (((.5, -.6, .65), .93, 2.6), ((-.75, -.25, .55), .955, 1.9), ((.2, .8, .5), .95, 1.5), ((.1, -.95, -.2), .96, .9)): a = a + k * np.clip((w @ unit(np.array(d)) - s) / (1 - s) * 4, 0, 1)
    return a


def light(A, D, X, n, deep, size, index=1.6, turns=6):
    """What is seen in the dots X of a facet with the normal n."""
    eye = -unit(n * 1. + np.array([.16, -.22, .3])); cos = -(eye @ n); shine = .07 + .93 * (1 - cos) ** 5; r = 1 / index; w = unit(eye * r + n * (r * cos - np.sqrt(1 - r * r * (1 - cos * cos)))); w = np.tile(w, (len(X), 1)); p = X - n * 1e-4 * size; much = np.ones(len(X)); out = np.zeros(len(X)); way = np.zeros(len(X))
    for _ in range(turns):
        v = w @ A.T; t = (D - p @ A.T) / np.where(v > 1e-9, v, np.inf); t = np.where(v > 1e-9, np.maximum(t, 0), np.inf); k = t.argmin(1); s = t[np.arange(len(k)), k]; p = p + w * s[:, None]; way += s; m = A[k]; c = (w * m).sum(1); q = 1 - index ** 2 * (1 - c * c); go = q > 0; f = np.where(go, .06 + .94 * (1 - np.sqrt(np.clip(q, 0, 1))) ** 5, 1.)
        o = w * index + m * (np.sqrt(np.clip(q, 0, 1)) - index * c)[:, None]; out += np.where(go, much * (1 - f) * sky(o) * np.exp(-deep * way / size * .5), 0); much = much * f; w = unit(w - 2 * c[:, None] * m); p = p - m * 1e-5 * size
    return out + much * .2, shine * sky(np.tile(eye + 2 * cos * n, (1, 1)))[0]


flat2 = lambda a, b: a[0] * b[:, 1] - a[1] * b[:, 0]


def shelves(sizes, N):
    """Places for the facets in the picture, all at one scale."""
    for scale in np.geomspace(8, .2, 110):
        at, x, y, high = {}, 2, 2, 0
        for i in sorted(range(len(sizes)), key=lambda i: -sizes[i][1]):
            w, h = np.ceil(np.array(sizes[i]) * (N / 16) * scale) + 5
            if x + w > N: x, y, high = 2, y + high, 0
            if y + h > N or w > N: break
            at[i] = (x, y); x += w; high = max(high, h)
        else: return at, (N / 16) * scale
    raise ValueError


def stone(P, F, T, old, how, N=N):
    """A cut stone in the place of the closed shape P, F with the corners T in its picture: polygons with their normals and places in a new picture of N x N, and that picture."""
    old = np.asarray(Image.fromarray(np.uint8(np.tile(old, (3, 3, 1)))).resize((384, 384), Image.BICUBIC), float)[128:256, 128:256]; mid = (P.min(0) + P.max(0)) / 2; inside = np.linalg.pinv((P[F] - mid).transpose(0, 2, 1))
    def hue(X):                                              # the old color in the same direction from the middle
        b = np.einsum('fij,nj->nfi', inside, X - mid); k = b.min(-1).argmax(1); b = np.clip(b[np.arange(len(X)), k], 0, None); b /= b.sum(1, keepdims=True); t = (b[:, :, None] * T[k]).sum(1) * 128 - .5; f = np.floor(t); g = t - f; f = f.astype(int); at = lambda x, y: old[(f[:, 1] + y) % 128, (f[:, 0] + x) % 128]
        return (at(0, 0) * (1 - g[:, :1]) + at(1, 0) * g[:, :1]) * (1 - g[:, 1:]) + (at(0, 1) * (1 - g[:, :1]) + at(1, 1) * g[:, :1]) * g[:, 1:]
    A, D, poly = cut(P, F, how['edge'], how['point'], how['tilt']); size = np.ptp(P, 0).max(); use = [i for i, p in enumerate(poly) if p is not None and np.ptp(p, 0).max() > size * .004]; flat = []
    for i in use:
        n = A[i]; x = unit(np.cross(n, (.0, .02, 1.) if abs(n[2]) < .95 else (0, 1, 0))); y = np.cross(n, x); c = np.stack([poly[i] @ x, poly[i] @ y], -1); lo = c.min(0); flat.append((n, x, y, c - lo, lo))
    at, scale = shelves([np.ptp(f[3], 0) for f in flat], N); A_, D_ = A[use], D[use]; image = np.zeros((N, N, 3)); parts, tone = [], []
    for j, (n, x, y, c, lo) in enumerate(flat):
        u, v = at[j]; w, h = np.ceil(np.ptp(c, 0) * scale).astype(int) + 4; px, py = np.meshgrid(np.arange(w) - 2., np.arange(h) - 2.); s = np.stack([px, py], -1).reshape(-1, 2) / scale + lo; X = s[:, :1] * x + s[:, 1:] * y + n * D_[j]; L = 0
        for a in (-1, 0, 1):                                 # nine rays for a dot
            for b in (-1, 0, 1): one, over = light(A_, D_, X + (x * a + y * b) / 3 / scale, n, how['deep'], size); L = L + one / 9
        edge = np.min([np.abs(flat2(np.roll(c, -1, 0)[i] - c[i], s - lo - c[i])) / max(1e-6, np.linalg.norm(np.roll(c, -1, 0)[i] - c[i])) for i in range(len(c))], 0) * scale; parts.append((j, int(u), int(v), w, h, L, over, hue(X), edge))
    mean = np.median(np.concatenate([p[5] for p in parts])); shade = np.mean([p[6] for p in parts])
    for j, u, v, w, h, L, over, C, edge in parts:
        t = np.clip(L / mean, 0, 4); g = .3 + .7 * t / (.5 + .5 * t); a = C * (g * how.get('tone', 1.) * (.74 + .26 * over / shade))[:, None] + (np.clip(t - 1.5, 0, 2.) * 54 + np.clip(over, 0, .4) * 60)[:, None] * (.35 + .65 * C / max(C.max(), 1)) + (np.exp(-(edge / .8) ** 2) * 26)[:, None]; image[v:v + h, u:u + w] = a.reshape(h, w, 3); tone.append((C.mean(0), a.mean(0), len(C)))
    return [(n, poly[use[j]], (c * scale + 2 + np.array(at[j]) + .5)) for j, (n, x, y, c, lo) in enumerate(flat)], image, np.average([t[0] for t in tone], 0, [t[2] for t in tone]).round(), np.average([t[1] for t in tone], 0, [t[2] for t in tone]).round()


def lay(q, bone, polys, N, off=(0, 0)):
    for n, p, uv in polys:
        f = [(0, i, i + 1) for i in range(1, len(p) - 1)]; f = f if np.cross(p[1] - p[0], p[2] - p[0]) @ n > 0 else [(a, c, b) for a, b, c in f]; put(q, {bone: np.eye(4)}, bone, p, (uv + off) / N, f, .999)


def corners(q): return np.array([v[2:5] for v in q.v], float), np.array([f[0][:3] for f in q.f]), np.array([[q.t[k][:2] for k in f[2][:3]] for f in q.f])


def jewel(content, folder, m, how):
    q = m.meshes[how['mesh']]; old = np.asarray(picture(os.path.join(content, 'item', folder), os.path.splitext(q.file)[0]).convert('RGB'), float); polys, image, was, now = stone(*corners(q), old, how); b = q.v[0][0]; q.v, q.n, q.t, q.f = [], [], [], []; lay(q, b, polys, N)
    print(folder, q.file, '->', len(q.f), 'facets', len(polys), 'old tone', was, 'new', now); q.file = how['own'] + '.jpg'; return Image.fromarray(np.uint8(np.clip(image, 0, 255)))


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for folder in sys.argv[3:] or TABLE:
        src = os.path.join(content, 'item', folder); name = next(f for f in os.listdir(src) if f.lower().endswith('.bmd')); m = bmd.load(os.path.join(src, name)); d = os.path.join(out, 'item', folder); os.makedirs(d, exist_ok=True)
        for how in TABLE[folder]: mufiles.write(jewel(content, folder, m, how), os.path.join(d, how['own'] + '.ozj'))
        bmd.save(m, os.path.join(d, name))
