"""zobeni.py <Content> <out Content> [folder ...]: the swords (item/00-swords), forged anew on the outline of the old ones.

A sword was a flat plate with a picture of a blade.  Here each loose piece is found by itself:
  plate  a thin piece: blade or guard.  It keeps its outline to the point; from the edge it rises in a ground bevel, a blade has a fuller or a ridge along its
         middle, and what the picture shows (engraving, scales, notches) stands out;
  grip   a round handle with a winding and a pommel;
  rest   anything else: made round, with the relief of its picture.
Every point takes its place in the old picture, so the colours are the same, and a sword stays as long, as wide and where it was in the hand.
"""
import os, sys
import numpy as np
import shapely
from shapely.geometry import Polygon, Point
from shapely.ops import unary_union
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, apali, mufiles, kalums
from karogs import blur
from muskuli import swell
from smede import add
from laudis import sub
unit = detail.unit; ITEM = 'item'
# cuts: where along it a welded sword is taken apart (blade | guard | grip); what the blade is like: see blade() and slab(); deep: how far the relief of the picture is raised on the pieces that keep their shape (in steps of `limit`)
TABLE = {
    '00-swords/000': dict(cuts=(-12.5, -8.4), how='ridge', bevel=2.2, smooth=False),
    '00-swords/001': dict(how='flat', bevel=3.2, grooves=((.70, 1.5, -76, -13),)),
    '00-swords/003': dict(how='flat', bevel=3.2, one=True, grooves=((.74, .8, -112, -22),)),
    '00-swords/004': dict(how='flat', bevel=5., one=True, grooves=((.72, 1.3, -98, -18),)),
    '00-swords/006': dict(how='flat', bevel=3.2, high=.35, inlay=True, smooth=False),
    '00-swords/009': dict(how='ridge', bevel=2., smooth=False),
    '00-swords/015': dict(how='flat', bevel=3.4, high=.3, inlay=True, smooth=False),
    '00-swords/002': dict(how='ridge', bevel=1., smooth=False, kinds={18: 'guard', 12: 'rest', 10: 'grip', 9: 'blade'}),
    '00-swords/005': dict(kinds={38: 'rest', 26: 'grip', 39: 'edge'}, edge=2.2),
    '00-swords/007': dict(cuts=(-18.5,), kinds={'*0': 'edge', 10: 'grip', '*1': 'guard'}, edge=3., high=.3),
    '00-swords/008': dict(cuts=(-15.,), kinds={'*0': 'edge', 10: 'grip', '*1': 'guard'}, edge=2.4, high=.6),
    '00-swords/011': dict(cuts=(-32.,), kinds={'*0': 'edge', 20: 'grip', '*1': 'guard'}, edge=2.),
    '00-swords/012': dict(how='flat', bevel=2.4, smooth=False, inlay=-48., kinds={60: 'guard', 56: 'guard', 38: 'grip', 14: 'blade'}),
    '00-swords/013': dict(kinds={38: 'rest', 26: 'grip', 39: 'edge'}, edge=2.2),
    '01-axes/000': dict(), '01-axes/001': dict(), '01-axes/002': dict(), '01-axes/003': dict(high=.25), '01-axes/004': dict(), '01-axes/005': dict(high=.3), '01-axes/006': dict(high=.35),
    '01-axes/008': dict(high=.4, kinds={62: 'axe'}),
    '02-maces/000': dict(kinds={3: 'spike'}), '02-maces/001': dict(kinds={98: 'star', 8: 'rod'}), '02-maces/002': dict(kinds={98: 'star', 10: 'rod'}), '02-maces/003': dict(kinds={8: 'rod', 12: 'grip'}),
    '03-spears/001': dict(kinds={32: 'rod'}), '03-spears/002': dict(kinds={36: 'rod', 10: 'grip'}), '03-spears/003': dict(high=.3), '03-spears/004': dict(high=.3, kinds={32: 'rod', 22: 'axe', 10: 'rod'}), '03-spears/005': dict(high=.3), '03-spears/006': dict(high=.3),
    '03-spears/007': dict(high=.3, kinds={24: 'auto'}),
    '05-staffs/000': dict(cuts=(-40,), kinds={'*0': 'rest', '*1': 'rod'}, deep=.3), '05-staffs/001': dict(cuts=(-55, 50), kinds={'*0': 'rest', '*1': 'shaft', '*2': 'rest'}, deep=.5),
    '05-staffs/002': dict(cuts=(-60, 65), kinds={'*0': 'rest', '*1': 'rod', '*2': 'rest'}, deep=.6, tone=.92), '05-staffs/003': dict(kinds={32: 'rod'}, deep=.5, tone=.91), '05-staffs/004': dict(kinds={36: 'rod', 23: 'rest'}, deep=.7, tone=.89),
    '05-staffs/005': dict(usual='rest', deep=.5), '05-staffs/007': dict(usual='rest', deep=.3), '05-staffs/009': dict(usual='rest', deep=.6), '05-staffs/010': dict(usual='rest', deep=.4),
    '02-maces/004': dict(usual='rest', deep=.5), '02-maces/005': dict(usual='rest', deep=.4), '02-maces/006': dict(usual='rest', deep=.5), '02-maces/007': dict(usual='rest', deep=.5),
    '06-shields/012': dict(usual='rest', deep=1.8), '06-shields/013': dict(usual='rest', deep=2.4),      # the other shields: rokasvairogi.py
    '03-spears/008': dict(usual='rest', deep=.5), '03-spears/010': dict(usual='rest', deep=.5),
}


def delaunay(pts):
    """Triangles over points, as rows of three indices."""
    for k in range(6):
        p = pts + np.random.RandomState(k).uniform(-1, 1, pts.shape) * 2e-4 * k
        try: g = shapely.delaunay_triangles(shapely.MultiPoint(p)); break
        except shapely.errors.GEOSException: pass
    at = {tuple(x): i for i, x in enumerate(p)}; c = shapely.get_coordinates(g).reshape(-1, 4, 2)[:, :3]; return np.array([[at[tuple(x)] for x in t] for t in c])


def picture(folder, name, clear=False):
    for end in ('-hd', ''):
        for e in ('.ozt', '.ozj') if clear else ('.ozj', '.ozt'):
            for f in os.listdir(folder):
                if f.lower() == name.lower() + end + e: return mufiles.read(os.path.join(folder, f))


def relief(im, fine=1.4, broad=9., gain=26.):
    """-1..1: light places of the picture stand out from what is round them."""
    w, h = im.size; k = 256 / max(w, h); L = np.asarray(im.convert('L').resize((max(8, int(w * k)), max(8, int(h * k)))), float); g = lambda r: (lambda x: np.exp(-(x / r) ** 2 / 2) / np.exp(-(x / r) ** 2 / 2).sum())(np.arange(-int(3 * r), int(3 * r) + 1)); wide = lambda r: blur(np.pad(L, 40, mode='edge'), g(r))[40:-40, 40:-40]
    return np.tanh((wide(fine) - wide(broad)) / gain)


def thick(X, low=2., high=8.):
    """A share 0..1 of the relief for points of a piece (corners X): none where it is thinner than `low`, so that spikes and horns keep their edges."""
    n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); a = np.linalg.norm(n, axis=1); r = np.random.default_rng(3); k = np.repeat(np.arange(len(X)), np.clip(a / a.sum() * 1500, 4, 200).astype(int)); S = np.einsum('ij,ijk->ik', r.dirichlet((1, 1, 1), len(k)), X[k]); M = (n / np.maximum(a, 1e-9)[:, None])[k]
    near = lambda p: np.linalg.norm(S - p, axis=1)
    def share(P):
        out = []
        for p in P: d = near(p); o = M @ M[d.argmin()] < -.3; out.append(d[o].min() if o.any() else high)
        return np.clip((np.array(out) - low) / (high - low), 0, 1)
    return share


def look(H, t):
    h, w = H.shape; x, y = np.clip(t[:, 0] * w - .5, 0, w - 1.001), np.clip(t[:, 1] * h - .5, 0, h - 1.001); a, b = x.astype(int), y.astype(int); f, g = x - a, y - b; return (H[b, a] * (1 - f) + H[b, a + 1] * f) * (1 - g) + (H[b + 1, a] * (1 - f) + H[b + 1, a + 1] * f) * g


class Old:
    """The old faces of one side of a piece, seen from that side: where a place lies in the picture and how far it stands out."""
    def __init__(self, X, T):
        self.X, self.T = X, T; self.D = np.stack([X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]], 2)[:, 1:, :]; self.M = np.linalg.inv(self.D)
    def __call__(self, p):
        w = np.einsum('nij,pnj->pni', self.M, p[:, None] - self.X[None, :, 0, 1:]); w = np.concatenate([1 - w.sum(2, keepdims=True), w], 2); k = w.min(2).argmax(1); w = w[np.arange(len(p)), k]; w = np.clip(w, 0, 1); w /= w.sum(1, keepdims=True); return np.einsum('pi,pij->pj', w, self.T[k]), np.einsum('pi,pi->p', w, self.X[k][:, :, 0])

    def seam(self, p, t):
        """Picture places for faces (n x 3 points): where two old faces that are apart in the picture meet, a new face keeps to one of them."""
        c = p.mean(1); w = np.einsum('nij,pnj->pni', self.M, c[:, None] - self.X[None, :, 0, 1:]); k = np.concatenate([1 - w.sum(2, keepdims=True), w], 2).min(2).argmax(1); b = np.einsum('pij,pvj->pvi', self.M[k], p - self.X[k][:, None, 0, 1:]); b = np.concatenate([1 - b.sum(2, keepdims=True), b], 2); u = np.einsum('pvi,pij->pvj', b, self.T[k]); u = np.clip(u, self.T[k].min(1)[:, None], self.T[k].max(1)[:, None]); return np.where((np.abs(u - t).max((1, 2)) > .03)[:, None, None], u, t)


def walk(ring, step):
    """Points along a closed line, its corners kept."""
    c = np.array(ring.coords)[:-1]; out = []
    for a, b in zip(c, np.roll(c, -1, 0)): n = max(1, int(round(np.linalg.norm(b - a) / step))); out += [a + (b - a) * i / n for i in range(n)]
    return out


def put(q, B, bone, P, T, F, crease=.86):
    """Faces with normals of their own; an edge sharper than `crease` stays an edge."""
    P, F, T = np.asarray(P, float), np.asarray(F), np.asarray(T, float); T = T if T.ndim == 3 else T[F]; g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); ok = np.linalg.norm(g, axis=1) > 1e-6; F, g, T = F[ok], g[ok], T[ok]; U = unit(g); at = {}; spot = [at.setdefault(tuple(np.round(p, 2)), len(at)) for p in P]; near = [[] for _ in at]; [near[spot[i]].append(k) for k, f in enumerate(F) for i in f]; bone = np.broadcast_to(bone, len(P)); seen = {}
    for k, f in enumerate(F):
        r = []
        for i, uv in zip(f, T[k]):
            l = [j for j in near[spot[i]] if U[j] @ U[k] > crease]; n = unit(g[l].sum(0) + 1e-12); z = (int(i), *np.round(n, 2), *np.round(uv, 4))
            if z not in seen: b = int(bone[i]); R, o = B[b][:3, :3], B[b][:3, 3]; seen[z] = (len(q.v), len(q.n), len(q.t)); q.v.append((b, 0, *(R.T @ (P[i] - o)))); q.n.append((b, 0, *(R.T @ n), 0, 0)); q.t.append((float(uv[0]), float(uv[1])))
            r.append(seen[z])
        q.f.append((*zip(*r), b''))


def slab(q, B, bone, X, T, H, high, step, soft=.8, wall=.55, edge=None):
    """A flat piece with its own outline: a wall all round it (or, with `edge`, a ground edge that wide), softened edges, and the relief of its picture."""
    n = unit(np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]) + 1e-12); S = unary_union([Polygon(x[:, 1:]).buffer(.03, join_style=2) for x in X if abs(Polygon(x[:, 1:]).area) > .01]).buffer(.1).buffer(-.12); S = max(S.geoms, key=lambda g: g.area) if S.geom_type == 'MultiPolygon' else S; S = S.simplify(.05)
    lo, hi = X[:, :, 0].min(), X[:, :, 0].max(); mid, thick = (lo + hi) / 2, (hi - lo) / 2; marks = [0, soft * .3, soft, soft + step * .7] if edge is None else [0, edge * .5, edge, edge + .4]; pts = []; rims = []
    for d in marks:
        g = S if d == 0 else S.buffer(-d, join_style=2)
        for s in getattr(g, 'geoms', [g]):
            if s.is_empty or s.geom_type != 'Polygon': continue
            for r in (s.exterior, *s.interiors):
                w = walk(r, step); pts += w
                if d == 0: rims.append(w)
    y0, z0, y1, z1 = S.bounds; inner = S.buffer(-(marks[-1] + step * .5)); grid = np.array([(y + (j % 2) * step / 2, z) for j, z in enumerate(np.arange(z0, z1, step * .87)) for y in np.arange(y0, y1, step)]); keep = shapely.contains_xy(inner, *grid.T) if not inner.is_empty else np.zeros(len(grid), bool); pts = np.array(pts + list(grid[keep])); _, one = np.unique(pts.round(3), axis=0, return_index=True); pts = pts[np.sort(one)]
    tri = delaunay(pts); tri = tri[shapely.contains_xy(S.buffer(.01), *pts[tri].mean(1).T)]; far = shapely.distance(S.boundary, shapely.points(pts)); at = {}
    for side in (1, -1):
        w = n[:, 0] * side > .05
        if not w.any(): w = n[:, 0] * side < -.05
        old = Old(X[w], T[w]); t, x = old(pts); full = np.maximum(np.abs(x - mid), thick * .8)
        if edge is None: h = thick * (wall + (1 - wall) * np.sqrt(np.clip(1 - (1 - np.clip(far / soft, 0, 1)) ** 2, 0, 1))); r = np.clip(far / soft - .2, 0, 1)
        else: h = full * np.clip(far / edge, 0, 1) * .9 + full * .1 * (far > edge + .2); r = np.clip(far / edge - .5, 0, 1)
        h = h + high * look(H, t) * r; P = np.c_[mid + side * h, pts]; F = tri.copy(); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])[:, 0] * side < 0; F[g] = F[g][:, ::-1]; put(q, B, bone, P, old.seam(pts[F], t[F]), F, .45 if edge is None else .9); at[side] = {tuple(p): (a, b) for p, a, b in zip(pts.round(3), P, t)}
    if edge is None:
        for w in rims:
            k = [tuple(np.round(p, 3)) for p in w]; L = len(k); P = [at[s][i][0] for s in (1, -1) for i in k]; U = [at[s][i][1] for s in (1, -1) for i in k]; F = [f for i in range(L) for f in ((i, (i + 1) % L, i + L), ((i + 1) % L, (i + 1) % L + L, i + L))]; P = np.array(P); F = np.array(F); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); out = P[F].mean(1) + unit(g) * .05
            if shapely.contains_xy(S, out[:, 1], out[:, 2]).mean() > .5: F = F[:, ::-1]
            put(q, B, bone, P, U, F)
    line = S.boundary
    far = lambda Q: shapely.distance(line, shapely.points(Q[..., 1:]))
    if edge is not None: none = np.zeros(1); return lambda Q: kalums.steel(Q, far(Q), edge, (none, none))
    return lambda Q: kalums.cast(Q, far(Q), 0)


def bend(S, turn=50, n=7):
    """The outline with its blunt corners made round; points and notches stay sharp."""
    def ring(r):
        c = np.array(r.coords)[:-1]; c = c[np.linalg.norm(c - np.roll(c, 1, 0), axis=1) > .5]; L = len(c); d = np.roll(c, -1, 0) - c; l = np.linalg.norm(d, axis=1); d = d / l[:, None]; k = np.degrees(np.arccos(np.clip((d * np.roll(d, 1, 0)).sum(1), -1, 1))); m = unit(d + np.roll(d, 1, 0)); out = []; t = np.arange(n)[:, None] / n
        for i in range(L): j = (i + 1) % L; a = d[i] if k[i] > turn else m[i]; b = d[i] if k[j] > turn else m[j]; out += list(c[i] * (1 + 2 * t) * (1 - t) ** 2 + c[j] * t * t * (3 - 2 * t) + l[i] * (a * t * (1 - t) ** 2 - b * t * t * (1 - t)))
        return out
    return Polygon(ring(S.exterior), [ring(i) for i in S.interiors]).buffer(0)


def axe(q, B, bone, X, T, H, high, step=2.2, edge=4.):
    """A flat head: ground sharp where the old one came to an edge, a wall with softened corners where it was thick."""
    n = unit(np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]) + 1e-12); S = unary_union([Polygon(x[:, 1:]).buffer(.03, join_style=2) for x in X if abs(Polygon(x[:, 1:]).area) > .01]).buffer(.05).buffer(-.06); S = max(S.geoms, key=lambda g: g.area) if S.geom_type == 'MultiPolygon' else S; S = bend(S.simplify(.08)); S = max(S.geoms, key=lambda g: g.area) if S.geom_type == 'MultiPolygon' else S
    mid = (X[:, :, 0].min() + X[:, :, 0].max()) / 2; thick = np.ptp(X[:, :, 0]) / 2; C = X.reshape(-1, 3); line = S.boundary; pts = []; rims = []
    for d in (0, .35, .9, edge, edge + .35):
        g = S if d == 0 else S.buffer(-d, join_style=2)
        for s in getattr(g, 'geoms', [g]):
            if s.is_empty or s.geom_type != 'Polygon': continue
            for r in (s.exterior, *s.interiors):
                w = walk(r.simplify(.04), step); pts += w
                if d == 0: rims.append(w)
    y0, z0, y1, z1 = S.bounds; grid = np.array([(y + (j % 2) * step / 2, z) for j, z in enumerate(np.arange(z0, z1, step * .87)) for y in np.arange(y0, y1, step)]); keep = shapely.contains_xy(S.buffer(-edge - .9), *grid.T); pts = np.array(pts + list(grid[keep])); _, one = np.unique(pts.round(3), axis=0, return_index=True); pts = pts[np.sort(one)]; tri = delaunay(pts); tri = tri[shapely.contains_xy(S.buffer(.01), *pts[tri].mean(1).T)]
    corner = {}
    for c in C: k = tuple(c[1:].round(1)); corner[k] = max(corner.get(k, 0), abs(c[0] - mid))
    ck, cv = np.array(list(corner)), np.array(list(corner.values())); on = shapely.distance(line, shapely.points(ck)) < 1.2; ck, cv = ck[on], cv[on]; cp = shapely.line_locate_point(line if line.geom_type == 'LineString' else S.exterior, shapely.points(ck)); o = np.argsort(cp); cp, cv, whole = cp[o], cv[o], S.exterior.length
    blunt = lambda p: np.interp(shapely.line_locate_point(S.exterior, shapely.points(p)), np.r_[cp[-1] - whole, cp, cp[0] + whole], np.r_[cv[-1], cv, cv[0]])
    far = shapely.distance(line, shapely.points(pts)); rim = blunt(pts); dull = np.clip((rim - .25) / .6, 0, 1); at = {}
    for side in (1, -1):
        w = n[:, 0] * side > .05
        if not w.any(): w = n[:, 0] * side < -.05
        old = Old(X[w], T[w]); t, x = old(pts); full = np.maximum(np.abs(x - mid), thick * .55); body = full + thick * .12; sharp = body * (.80 * np.clip(far / edge, 0, 1) + .20 * np.clip((far - edge) / .35, 0, 1)); wall = np.maximum(full, rim) * (.72 + .28 * np.sqrt(np.clip(1 - (1 - np.clip(far / .9, 0, 1)) ** 2, 0, 1))); h = sharp * (1 - dull) + wall * dull + high * look(H, t) * np.clip(far / edge - .6, 0, 1); P = np.c_[mid + side * h, pts]; F = tri.copy(); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])[:, 0] * side < 0; F[g] = F[g][:, ::-1]; put(q, B, bone, P, old.seam(pts[F], t[F]), F, .9); at[side] = {tuple(p): (a, b) for p, a, b in zip(pts.round(3), P, t)}
    for w in rims:
        k = [tuple(np.round(p, 3)) for p in w]; L = len(k); P = np.array([at[s][i][0] for s in (1, -1) for i in k]); U = [at[s][i][1] for s in (1, -1) for i in k]; F = np.array([f for i in range(L) for f in ((i, (i + 1) % L, i + L), ((i + 1) % L, (i + 1) % L + L, i + L))]); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); big = np.linalg.norm(g, axis=1) > 1e-3; F, g = F[big], g[big]
        if not len(F): continue
        out = P[F].mean(1) + unit(g) * .05; F = F[:, ::-1] if shapely.contains_xy(S, out[:, 1], out[:, 2]).mean() > .5 else F; put(q, B, bone, P, U, F)
    def draw(Q):
        p = Q[..., 1:].reshape(-1, 2); d = shapely.distance(line, shapely.points(p)).reshape(Q.shape[:2]); k = np.clip((blunt(p) - .25) / .6, 0, 1).reshape(Q.shape[:2]); none = np.zeros(1); return kalums.steel(Q, d, edge, (none, none)) * (1 - k) + kalums.cast(Q, d, 0) * k
    return draw


def curve(y, v, at):
    """A smooth line through the corners (y, v); where the old line turns sharply it still turns."""
    o = np.argsort(y, kind='stable'); y, v = np.array(y)[o], np.array(v)[o]; d = np.diff(v) / np.maximum(np.diff(y), 1e-6); m = np.r_[d[:1], (d[1:] + d[:-1]) / 2, d[-1:]]; sharp = np.r_[False, np.abs(d[1:] - d[:-1]) > .55, False]; k = np.clip(np.searchsorted(y, at) - 1, 0, len(y) - 2); h = np.maximum(y[k + 1] - y[k], 1e-6); t = np.clip((at - y[k]) / h, 0, 1); a, b = np.where(sharp[k], d[k], m[k]), np.where(sharp[k + 1], d[k], m[k + 1])
    return v[k] * (1 + 2 * t) * (1 - t) ** 2 + v[k + 1] * t * t * (3 - 2 * t) + h * (a * t * (1 - t) ** 2 - b * t * t * (1 - t))


def blade(q, B, bone, X, T, H, how, high, grooves=(), bevel=3., one=False, smooth=True, inlay=False):
    """A blade that lies along y: rows across it, each with a ground edge, a flat or a ridge, and grooves (place across it 0..1, half width, from, to along it)."""
    n = unit(np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]) + 1e-12); V = np.unique(X.reshape(-1, 3).round(2), axis=0); ys = np.unique(V[:, 1].round(1)); S = unary_union([Polygon(x[:, 1:]).buffer(.03, join_style=2) for x in X if abs(Polygon(x[:, 1:]).area) > .01]); ring = np.array(S.simplify(.15).exterior.coords)[:-1]; y0, y1 = ring[:, 0].min() + .03, ring[:, 0].max() - .03
    def span(y):
        g = S.intersection(shapely.LineString([(y, -999), (y, 999)])); return g.bounds[1], g.bounds[3]
    lo0, hi0 = span(y0 + .02), span(y1 - .02); mids = lambda y, z: z > np.mean(span(np.clip(y, y0 + .03, y1 - .03))); up = [p for p in ring if mids(*p)]; dn = [p for p in ring if not mids(*p)]
    for L, j in ((up, 1), (dn, 0)): L += [np.array((y0, lo0[j])), np.array((y1, hi0[j]))]
    def line(L):
        L = sorted(map(tuple, L)); k = [L[0]]
        for p in L[1:]:
            if p[0] - k[-1][0] > .4: k.append(p)
        return np.array(k)
    up, dn = line(up), line(dn); rows = np.unique(np.r_[y0, y0 + .6, y0 + 1.5, np.linspace(y0, y1, int((y1 - y0) / 3) + 2), up[:, 0], dn[:, 0], y1]); rows = rows[np.r_[True, np.diff(rows) > .25]]; f = curve if smooth else (lambda y, v, at: np.interp(at, y, v)); top, low = f(*up.T, rows), f(*dn.T, rows); mid = (X[:, :, 0].max() + X[:, :, 0].min()) / 2; thick = np.ptp(X[:, :, 0]) / 2; half = np.maximum(top - low, .02) / 2
    cut = np.array([0, .5, 1, 1.12]); N = 13; flat = np.linspace(0, 1, N + 1)[1:-1]
    for side in (1, -1):
        w = n[:, 0] * side > .02; old = Old(X[w], T[w]); P = []; U = []
        for y, a, b, hw in zip(rows, low, top, half):
            e = min(bevel, hw * .5); c = np.r_[cut * e, e * 1.12 + (hw * 2 - e * 2.24) * flat, hw * 2 - cut[::-1] * e]; z = a + c; t, x = old(np.c_[np.full(len(z), y), z]); near = np.minimum(c, hw * 2 - c)
            if one: near = np.where(c > hw, e * 1.2 + (hw * 2 - c) * 0 + e * 0, c); blunt = np.clip((hw * 2 - c) / .5, 0, 1)
            full = max(np.abs(x - mid).max(), min(thick * .75, hw * .6)); rise = np.clip(near / e, 0, 1); v = (c / (hw * 2))
            h = full * (.72 * rise + .05 * np.clip((near / e - 1) / .12, 0, 1)) if how != 'ridge' else full * (.5 * rise + .62 * np.clip((near - e) / max(hw - e, .01), 0, 1))
            if how != 'ridge': h += full * .23 * np.sin(np.pi * v)
            if one: h *= np.sqrt(blunt) * .999 + .001
            for g, width, s, u in grooves:
                fade = np.clip(min((y - s) / 4, (u - y) / 1.5), 0, 1); dist = np.abs(z - (a + g * hw * 2)) / (width * min(1, hw / 4)); h -= full * .55 * fade * np.sqrt(np.clip(1 - dist ** 2, 0, 1)) - full * .10 * fade * np.clip(1 - np.abs(dist - 1.15) / .25, 0, 1)
            h += high * look(H, t) * np.clip(near / e - .6, 0, 1); h[[0, -1]] = 0; P += list(np.c_[mid + side * h, np.full(len(z), y), z]); U += list(t)
        w = len(P) // len(rows); F = np.array([f for i in range(len(rows) - 1) for j in range(w - 1) for k in [i * w + j] for f in ((k, k + w, k + w + 1), (k, k + w + 1, k + 1))]); P = np.array(P); g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])[:, 0].sum() * side < 0; put(q, B, bone, P, U, F[:, ::-1] if g else F, .93)
    def draw(Q):
        y, z = Q[..., 1], Q[..., 2]; a, b = np.interp(y, rows, low), np.interp(y, rows, top); hw = (b - a) / 2; c = z - a; near = c if one else np.minimum(c, hw * 2 - c); deep, slope = np.zeros(y.shape), np.zeros(y.shape)
        for g, width, s, u in grooves: r = width * np.minimum(1, hw / 4); d = (z - (a + g * hw * 2)) / r; fade = np.clip(np.minimum((y - s) / 4, (u - y) / 1.5), 0, 1); deep = np.maximum(deep, fade * np.sqrt(np.clip(1 - d ** 2, 0, 1))); slope += fade * (np.exp(-((d + 1.1) / .22) ** 2) * .9 - np.exp(-((d - .8) / .25) ** 2) * .8)
        return kalums.steel(Q, near, np.minimum(bevel, np.maximum(hw, .1) * .5), (deep, slope))
    w = n[:, 0] > .02; old = Old(X[w], T[w]); gy, gv = np.linspace(y0, y1, 220), np.linspace(.03, .97, 48); a, b = np.interp(gy, rows, low), np.interp(gy, rows, top); place = old(np.c_[np.repeat(gy, 48), (a[:, None] + (b - a)[:, None] * gv).ravel()])[0]
    def even(C, Q):
        """The old dots make steps along a slanting line: even the colours out along the blade."""
        c = np.stack([look(C[..., i], place) for i in range(3)], 1).reshape(220, 48, 3); r = np.arange(-18, 19); g = np.exp(-(r / 5.) ** 2 / 2); g /= g.sum(); p = np.pad(c, ((18, 18), (0, 0), (0, 0)), mode='edge'); c = sum(k * p[18 + i:238 + i] for i, k in zip(r, g)); y, z = Q[..., 1], Q[..., 2]; a, b = np.interp(y, rows, low), np.interp(y, rows, top); t = np.c_[((z - a) / np.maximum(b - a, .05) - .03).ravel() / .94, (y - y0).ravel() / (y1 - y0)]
        new = np.stack([look(c[..., i], t) for i in range(3)], 1).reshape(C.shape); return new if inlay is False else np.where((y < inlay)[..., None], new, C)
    if inlay is not True: draw.even = even
    return draw


def grip(q, B, bone, X, T, H, sides=14, plain=False, blunt=False):
    lo, hi = X[:, :, 1].min(), X[:, :, 1].max(); own = np.unique(X[:, :, 1].round(1)); n = unit(np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]) + 1e-12); rows = np.r_[lo, np.linspace(lo + .2, hi - .1, max(10, int((hi - lo) / (4 if plain else .8)))), hi]; rows = np.unique(np.r_[rows, own]) if plain else rows; rows = rows[(rows > lo + .5) & (rows < hi - .5)]; rows = np.r_[lo, lo + .2, rows[np.r_[True, np.diff(rows) > .18]], hi - .1, hi]; old = [Old(X[w], T[w]) if (w := n[:, 0] * s > .15).any() else None for s in (1, -1)]; P, U, E = [], [], []; last = None
    def cut(y):
        c = []
        for x in X:
            for a, b in zip(x, np.roll(x, -1, 0)):
                if (a[1] - y) * (b[1] - y) <= 0 and abs(a[1] - b[1]) > 1e-6: c.append(a + (b - a) * (y - a[1]) / (b[1] - a[1]))
        return np.array(c)[:, [0, 2]] if len(c) > 2 else None
    full = None      # blunt: the last whole section goes on to the upper end, where the old corners were cut askew
    for k, y in enumerate(rows):
        c = cut(np.clip(y, lo + .15, hi - .15)); last = c = last if c is None else c; mn, mx = c.min(0), c.max(0); mn, mx = (full if blunt and y > 0 and full is not None and ((mx - mn) < .9 * (full[1] - full[0])).any() else (mn, mx)); full = mn, mx; m, r = (mn + mx) / 2, np.maximum((mx - mn) / 2, .25); t = (y - lo) / (hi - lo); a = np.arange(sides + 1) * 2 * np.pi / sides; wind = np.ones(len(a)) if plain else 1 + .075 * np.abs(np.sin((y - lo) * 1.25 + a / 2)) - .03; e = np.sqrt(np.clip(1 - np.clip((t - .955) / .05, 0, 1) ** 2, 0, 1)) if 0 < k < len(rows) - 1 else .0; e = 1. if plain and 0 < k < len(rows) - 1 else e; r = np.maximum(r, r.max() * (.28 if plain else .62))
        x, z = np.cos(a) * r[0] * wind * max(e, .0), np.sin(a) * r[1] * wind * max(e, .0); P += list(np.c_[m[0] + x, np.full(len(a), y), m[1] + z]); zz = m[1] + np.sin(a) * (mx - mn)[1] / 2 * .94
        for s, zq, c_ in zip(np.cos(a), zz, a): o = old[0 if s >= 0 else 1] or old[1 if s >= 0 else 0]; U.append(o(np.array([[y, zq]]))[0][0]); E.append((y, zq, s))
    F = []; w = sides + 1
    for i in range(len(rows) - 1):
        for j in range(sides): k = i * w + j; F += [(k, k + w, k + w + 1), (k, k + w + 1, k + 1)]
    F = np.array(F); P = np.array(P); c = P[:len(rows) * w].reshape(-1, w, 3).mean(1)[np.minimum(F[:, 0] // w, len(rows) - 1)]; g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])
    if ((P[F].mean(1) - c) * g)[:, [0, 2]].sum() < 0: F = F[:, ::-1]
    U, E = np.array(U)[F], np.array(E)[F]; near = E[:, :, 2].mean(1) >= 0
    for side, w in ((0, near), (1, ~near)):
        o = old[side] or old[1 - side]
        if w.any(): U[w] = o.seam(E[w][:, :, :2], U[w])
    put(q, B, bone, P, U, F, .5); mz, rz = (X[:, :, 2].min() + X[:, :, 2].max()) / 2, np.ptp(X[:, :, 2]) / 2
    if plain: return kalums.rod
    return lambda Q: kalums.wrap(Q, (Q[..., 1] - lo) * 1.25 + np.arcsin(np.clip((Q[..., 2] - mz) / rz, -1, 1)) / 2)


def fine(X, T, n=4):
    """Every face cut into n * n."""
    g = [(i, j) for i in range(n + 1) for j in range(n + 1 - i)]; at = {p: k for k, p in enumerate(g)}; w = np.array([((n - i - j) / n, i / n, j / n) for i, j in g]); f = np.array([t for i, j in g if i + j < n for t in ([(at[i, j], at[i + 1, j], at[i, j + 1])] + ([(at[i + 1, j], at[i + 1, j + 1], at[i, j + 1])] if i + j < n - 1 else []))]); L = len(w)
    return np.einsum('kc,ncd->nkd', w, X).reshape(-1, 3), np.einsum('kc,ncd->nkd', w, T).reshape(-1, 2), np.concatenate([f + L * i for i in range(len(X))])


def spike(q, B, bone, X, T, sunk=0.):
    """A pyramid made a round thorn: a collar at its foot, hollow flanks, the same point."""
    V = X.reshape(-1, 3).round(2); u, c = np.unique(V, axis=0, return_counts=True); tip = u[c.argmax()]; foot = u[np.linalg.norm(u - tip, axis=1) > 1]; m = foot.mean(0); ax = unit(m - tip); L = ((m - tip) * ax).sum(); r0 = np.linalg.norm((foot - m) - ((foot - m) @ ax)[:, None] * ax, axis=1).mean() * .86; P, U, F = fine(X, T, 6); d = P - tip; h = np.clip(d @ ax / L, 0, 1); rad = d - (d @ ax)[:, None] * ax; r = r0 * h ** 1.25 * (1 + .30 * np.exp(-((h - .84) / .05) ** 2)) + .03; out = unit(rad + 1e-7); P = tip + ax * (h * (L + sunk))[:, None] + out * r[:, None]; put(q, B, bone, P, U, F, .4)


def star(q, B, bone, X, T, H):
    """A ball with thorns: the ball round, every thorn round, a ring where it is riveted on."""
    V = X.reshape(-1, 3).round(2); u = np.unique(V, axis=0); c = (u.min(0) + u.max(0)) / 2
    for _ in range(5): d = np.linalg.norm(u - c, axis=1); ball = d < np.median(d) * 1.22; A = np.c_[2 * u[ball], np.ones(ball.sum())]; c = np.linalg.lstsq(A, (u[ball] ** 2).sum(1), rcond=None)[0][:3]
    R = np.linalg.norm(u[ball] - c, axis=1).mean(); tips = [t for t in u if np.linalg.norm(t - c) > R * 1.22]; has = lambda x, t: (np.abs(x - t).sum(1) < .05).any(); thorn = np.array([next((i for i, t in enumerate(tips) if has(x, t)), -1) for x in X.round(2)]); P, U, F = fine(X[thorn < 0], T[thorn < 0], 3); d = unit(P - c); put(q, B, bone, c + d * (R * 1.0 + .5 * look(H, U))[:, None], U, F, .5)
    for i, t in enumerate(tips):
        if (thorn == i).sum() > 2: spike(q, B, bone, X[thorn == i], T[thorn == i], R * .12); a = unit(t - c); w = X[thorn == i].reshape(-1, 3); k = T[thorn == i].reshape(-1, 2)[np.argmax(np.linalg.norm(w - t, axis=1))]; r = np.linalg.norm(np.cross(w - c, a), axis=1).max() * .74; e = unit(np.cross(a, [.3, .5, .8])); g = np.cross(a, e); n = 16; b = np.arange(n) * 2 * np.pi / n; ring = lambda rr, hh: c + a * hh + np.outer(np.cos(b), e) * rr + np.outer(np.sin(b), g) * rr; z = np.sqrt(max(R * R - r * r, 1)); Q = np.concatenate([ring(r * 1.22, z - .9), ring(r * 1.22, z + .5), ring(r * .98, z + 1.0), ring(r * .6, z + 1.0)]); G = np.array([f for j in range(3) for s_ in range(n) for x, y in [(j * n + s_, j * n + (s_ + 1) % n)] for f in ((x, y, y + n), (x, y + n, x + n))]); N = np.cross(Q[G[:, 1]] - Q[G[:, 0]], Q[G[:, 2]] - Q[G[:, 0]]); G = G[:, ::-1] if ((Q[G].mean(1) - c - a * (z - 2)) * N).sum() < 0 else G; put(q, B, bone, Q, np.tile(k, (len(Q), 1)), G, .7)


def apart(fs, P):
    """The faces of a flat piece, by the separate islands of its outline."""
    S = unary_union([Polygon(P[list(f[0][:3])][:, 1:]).buffer(.03, join_style=2) for f in fs]); g = [x for x in getattr(S, 'geoms', [S]) if x.area > 1]
    if len(g) < 2: return [fs]
    at = [int(np.argmin([x.distance(Point(*P[list(f[0][:3])][:, 1:].mean(0))) for x in g])) for f in fs]; return [[f for f, a in zip(fs, at) if a == i] for i in range(len(g))]


def plain(Q):
    return 1 + .07 * kalums.noise(Q[..., 1] * 4, Q[..., 2] * 4 + Q[..., 0]) + .05 * kalums.noise(Q[..., 1] * 11, Q[..., 2] * 11 + Q[..., 0] * 3)


plain.crisp, plain.rim = 90, .15


def rounder(m, q):
    """The smooth surface every old model gets in the build (detail.py), for a part that keeps its picture or its shape."""
    x = m.meshes; m.meshes = [q]; detail.refine(m); m.meshes = x; return q


def make(content, out, k):
    src, folder = os.path.join(content, ITEM, k), os.path.join(out, ITEM, k); os.makedirs(folder, exist_ok=True); name = next(f for f in os.listdir(src) if f.lower().endswith('.bmd')); m = bmd.load(os.path.join(src, name)); B = [np.array(b) for b in detail.pose(m)]; w = dict(TABLE[k]); deep, limit, tone = (w.pop(a, b) for a, b in (('deep', 0), ('limit', 2.6), ('tone', 1))); usual = w.pop('usual', None); cuts, kinds, how, high, edge = (w.pop(a, b) for a, b in (('cuts', ()), ('kinds', {}), ('how', None), ('high', 0), ('edge', 2.))); tell = []
    for count, q in enumerate(m.meshes):
        old = q.file.rsplit('.', 1)[0]
        if len(q.f) < 7 and not q.file.lower().endswith('.tga'): continue       # a glow: added to what is behind it, stays
        if q.file.lower().endswith('.tga'): mufiles.write(kalums.leaf(picture(src, old, True)), os.path.join(folder, f'own{old.lower()}.ozt')); q.file = f'own{old.lower()}.tga'; rounder(m, q); continue
        im = picture(src, old)
        if im is None or old.lower().endswith('_r'): rounder(m, q); continue      # a picture of another item, or one the game adds as light
        H = relief(im); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); parts = []; paint = []; new = sub(q, []); rest = []; new.v, new.n, new.t, new.f = [], [], [], []
        for fs in apali.pieces(q, P):
            at = [int(np.searchsorted(cuts, P[list(f[0][:3])][:, 1].mean())) for f in fs]
            for c in sorted(set(at)):
                g = [f for f, a in zip(fs, at) if a == c]; X = P[[i for f in g for i in f[0][:3]]]; size = np.ptp(X, axis=0); kind = {'auto': None}.get(kinds.get(len(fs)), kinds.get(len(fs))) or kinds.get(f'*{c}') or usual or ('blade' if k[:2] == '00' and size[1] > 50 and size[0] < 7 else 'rod' if k[:2] != '00' and size[1] > 50 and (size[2] < 7 or size[1] > 150) else 'grip' if X[:, 1].max() > 5 and size[2] < 14 and len(g) > 7 else 'axe' if k[:2] in ('01', '03') and size[2] > 20 and size[0] < 9 else 'guard' if size[0] < 6 and size[2] > 8 and len(g) > 5 else 'rest'); parts += [(kind, x) for x in (apart(g, P) if kind in ('edge', 'guard') else [g])]
        for kind, fs in parts:
            X, T = np.array([P[list(f[0][:3])] for f in fs]), np.array([[q.t[i][:2] for i in f[2][:3]] for f in fs]); bone = q.v[fs[0][0][0]][0]; tell.append(f'{kind} {len(fs)}')
            if kind == 'blade': draw = blade(new, B, bone, X, T, H, how, high, **w)
            elif kind == 'grip': draw = grip(new, B, bone, X, T, H)
            elif kind in ('rod', 'shaft'): draw = grip(new, B, bone, X, T, H, plain=True, blunt=kind == 'shaft')
            elif kind == 'axe': draw = axe(new, B, bone, X, T, H, high)
            elif kind in ('spike', 'star'): star(new, B, bone, X, T, H) if kind == 'star' else spike(new, B, bone, X, T); draw = lambda Q: 1 + .07 * kalums.noise(Q[..., 1] * 3, Q[..., 2] * 3 + Q[..., 0]) + .05 * kalums.noise(Q[..., 1] * 8, Q[..., 2] * 8 + Q[..., 0] * 3)
            elif kind == 'guard': draw = slab(new, B, bone, X, T, H, .25, 1.3)
            elif kind == 'edge': draw = slab(new, B, bone, X, T, H, high, 1.9 if high else 3., edge=edge)
            else: rest += fs; draw = plain
            n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0])[:, 0]; face = n > .05 * np.abs(n).max(); paint.append((T[face], X[face], draw) if face.any() and kind not in ('rest', 'spike', 'star') else (T, X, draw))
        same = [p for p in paint if p[2].__name__ == 'plain']       # untouched pieces share places in the picture: painted in one go, or their borders show
        if same: paint = [p for p in paint if p[2].__name__ != 'plain'] + [(np.concatenate([p[0] for p in same]), np.concatenate([p[1] for p in same]), plain)]
        if rest: o = rounder(m, sub(q, rest)); deep and swell(o, B, H, {None: deep}, limit, 3, where=thick(np.array([P[list(f[0][:3])] for f in rest]))); add(new, o)
        q.v, q.n, q.t, q.f = new.v, new.n, new.t, new.f; z = max(1, next(z for z in (16, 8, 4, 2, 1) if im.size[0] * im.size[1] * z * z <= 2 ** 19)); own = 'own' + name[:-4].lower() + 'abcdefghij'[count] * (count > 0); paint.sort(key=lambda p: (p[2] is plain, -np.ptp(p[0].reshape(-1, 2), axis=0).prod())); mufiles.write(kalums.paint(im, paint, (im.size[0] * z, im.size[1] * z)).point(lambda c: c * tone), os.path.join(folder, own + '.ozj')); q.file = own + '.jpg'
    bmd.save(m, os.path.join(folder, name)); print(k, tell, [(q.file, len(q.v), len(q.f)) for q in m.meshes])


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or TABLE: make(content, out, k)
