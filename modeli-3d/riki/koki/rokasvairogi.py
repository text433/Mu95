"""rokasvairogi.py <Content> <out Content> [NNN ...]: the shields a hero carries (item/06-shields), built anew on the outline of the old ones.

A shield was a cone of eight triangles.  Now its outline is round where it was meant to be, the face is dished, a rim runs round it and what its picture shows
(a skull, a beast, scrolls) stands out.  The wooden one is of boards with an iron boss and rivets, the steel one has a twisted rope for a rim and curved horns.
Colours come from the old picture, place by place; the new picture (kalums.py) is finer.
Some shields were a flat card with a cut-out picture: the ribs of the Skull Shield, the lattice of the Plate Shield and the golden frames of the Legendary,
Grand Soul and Elemental Shields.  These are now cut from real metal or bone along the same outline (outline, plate), with holes, walls and a back.
The feathers of the Elven Shield bow like a wing.  The Bronze and the Dragon Shield keep their shape and are made by zobeni.py.
"""
import os, sys
import numpy as np
import shapely
from shapely.geometry import Polygon, Point
from shapely.ops import unary_union
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
from PIL import Image, ImageFilter
import bmd, detail, apali, mufiles, kalums
from laudis import sub
from zobeni import unit, picture, relief, look, Old, walk, put, delaunay, bend, rounder, thick, fine
from muskuli import swell
from smede import add
ITEM = 'item/06-shields'
# high: how far the picture stands out; rim: (width, height) of the border; boards: how many boards; small: what the small pieces are
TABLE = {
    '000': dict(boards=7, rim=(2.6, .9), small='boss', step=2.),
    '001': dict(rope=1.5, small='horn', step=2.),
    '002': dict(high=.55, rim=(2., .7), step=1.5),
    '004': dict(high=1.9, rim=(2.2, .8), step=1.3, fine=3.2, broad=15.),
    '007': dict(high=.9, rim=(1.8, .8), small='spike', step=1.6),
    '003': dict(plate=dict(feathers=(3.4, 2.2), gain=.18), deep=.5),
    '006': dict(plate=dict(high=2.6, thick=2.2, step=1.2, edge=.9, gain=.18), deep=.7),
    '008': dict(high=.8, rim=(1.6, .6), step=1.4),
    '009': dict(plate=dict(high=.8, thick=1.5, step=1.2, edge=.35, gain=.2, crisp=95), fine=1.2, broad=7.),
    '014': dict(plate=dict(all=True, high=.35, thick=1.4, step=1.9, edge=.6, tube=(.9, 1.5), lift=.3, gain=.2, smooth=12)),
    '015': dict(plate=dict(all=True, high=.35, thick=1.4, step=1.2, edge=.45, tube=(.9, 1.5), lift=.3, gain=.2, smooth=12)),
    '016': dict(plate=dict(all=True, high=.35, thick=1.4, step=1.6, edge=.5, tube=(1., 1.6), lift=.3, gain=.2, smooth=12)),
    '010': dict(high=.55, rim=(5.6, 1.1), step=1.3, rings=((.40, .47, 1.1), (.0, .40, .5)), studs=(8, .437, 1.55)),
}


def shell(q, B, bone, X, T, H, high=0, rim=None, boards=0, rope=0, step=2., rings=(), studs=None, **_):
    n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); front = n[:, 0] > 0; S = unary_union([Polygon(x[:, 1:]).buffer(.03, join_style=2) for x in X[front] if Polygon(x[:, 1:]).area > .01]).buffer(.1).buffer(-.12); S = max(S.geoms, key=lambda g: g.area) if S.geom_type == 'MultiPolygon' else S; S = bend(S.simplify(.1), 62); line = S.exterior
    w, tall = rim or (0, 0); marks = [0, .4, 1.] + ([w - .3, w, w + .5] if w else []); pts = []; first = None
    for d in marks:
        g = S if d == 0 else S.buffer(-d, join_style=2); p = walk((max(g.geoms, key=lambda a: a.area) if g.geom_type == 'MultiPolygon' else g).exterior.simplify(.03), step); pts += p; first = first or p
    y0, z0, y1, z1 = S.bounds; joints = [z0 + (z1 - z0) * i / boards for i in range(1, boards)] if boards else []
    for z in joints:
        for s in (-.45, -.12, .12, .45):
            k = S.buffer(-marks[-1] - .3).intersection(shapely.LineString([(y0, z + s), (y1, z + s)])); pts += [np.array((y, z + s)) for y in np.arange(k.bounds[0], k.bounds[2], step * 1.6)] if not k.is_empty else []
    grid = np.array([(y + (j % 2) * step / 2, z) for j, z in enumerate(np.arange(z0, z1, step * .87)) for y in np.arange(y0, y1, step)]); keep = shapely.contains_xy(S.buffer(-marks[-1] - step * .5), *grid.T)
    if joints: keep &= np.abs(grid[:, 1:] - np.array(joints)).min(1) > .8
    pts = np.array(pts + list(grid[keep])); _, one = np.unique(pts.round(3), axis=0, return_index=True); pts = pts[np.sort(one)]; tri = delaunay(pts); tri = tri[shapely.contains_xy(S.buffer(.01), *pts[tri].mean(1).T)]; far = shapely.distance(line, shapely.points(pts)); t, x = Old(X[front], T[front])(pts)
    # the old cone, made round
    e = np.unique(np.sort(np.concatenate([tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]]), 1), axis=0); edge = far < .01; deg = np.bincount(e.ravel(), minlength=len(pts)); base = x.copy()
    for _ in range(int(160 / step ** 2)): s = np.bincount(e[:, 0], x[e[:, 1]], len(pts)) + np.bincount(e[:, 1], x[e[:, 0]], len(pts)); x = np.where(edge, base, .4 * x + .6 * s / np.maximum(deg, 1))
    x += (base.max() - x.max()) * np.clip((x - x[edge].mean()) / max(x.max() - x[edge].mean(), .1), 0, 1); shape = x.copy()
    if w: x = x + tall * np.where(far < w, np.sqrt(np.clip(1 - (1 - np.clip(far / 1., 0, 1)) ** 2, 0, 1)), np.clip(1 - (far - w) / .4, 0, 1))
    if boards: x = x - .55 * np.exp(-(np.abs(pts[:, 1:] - np.array(joints)).min(1) / .28) ** 2) * (far > w + .3) + .12 * np.sin(np.floor((pts[:, 1] - z0) / (z1 - z0) * boards) * 5.1)
    mid = np.array(S.centroid.coords[0]); big = np.linalg.norm(np.array(line.coords) - mid, axis=1).mean(); away = np.linalg.norm(pts - mid, axis=1) / big
    for a, b, h in rings: x = x + h * np.clip((away - a) * big / .7, 0, 1) * np.clip((b - away) * big / .7, 0, 1) if a else x + h * np.clip((b - away) * big / .7, 0, 1)
    x += high * look(H, t) * np.clip((far - w) / 1.5, 0, 1); P = np.c_[x, pts]; g = np.cross(P[tri[:, 1]] - P[tri[:, 0]], P[tri[:, 2]] - P[tri[:, 0]])[:, 0] < 0; F = tri.copy(); F[g] = F[g][:, ::-1]; put(q, B, bone, P, t, F, .35)
    # the back: the same dish a finger behind, and the wall between them
    thick = 1.7; back = [p for p in first] + list(grid[shapely.contains_xy(S.buffer(-3.), *grid.T)][::5]); back = np.array(back); _, one = np.unique(back.round(3), axis=0, return_index=True); back = back[np.sort(one)]; bt = delaunay(back); bt = bt[shapely.contains_xy(S.buffer(.01), *back[bt].mean(1).T)]; at = {tuple(p): i for i, p in enumerate(pts.round(3))}; near = np.array([at.get(tuple(p), -1) for p in back.round(3)]); near = np.where(near < 0, [np.argmin(((pts - p) ** 2).sum(1)) for p in back], near); bx = shape[near] - thick
    bu = Old(X[~front], T[~front])(back)[0] if (~front).any() else t[near]; P2 = np.c_[bx, back]; F = bt.copy(); g = np.cross(P2[F[:, 1]] - P2[F[:, 0]], P2[F[:, 2]] - P2[F[:, 0]])[:, 0] > 0; F[g] = F[g][:, ::-1]; put(q, B, bone, P2, bu, F, .7)
    k = [at[tuple(np.round(p, 3))] for p in first]; L = len(k); W = np.r_[P[k], np.c_[shape[k] - thick, pts[k]]]; U = np.r_[t[k], t[k]]; F = np.array([f for i in range(L) for f in ((i, (i + 1) % L, i + L), ((i + 1) % L, (i + 1) % L + L, i + L))]); g = np.cross(W[F[:, 1]] - W[F[:, 0]], W[F[:, 2]] - W[F[:, 0]]); out = W[F].mean(1) + unit(g + 1e-9) * .05; F = F[:, ::-1] if shapely.contains_xy(S, out[:, 1], out[:, 2]).mean() > .5 else F; put(q, B, bone, W, U, F)
    if rope:        # two strands twisted round each other along the edge
        c = np.array([line.interpolate(s).coords[0] for s in np.linspace(0, line.length, 97)[:-1]]); N = len(c); m = c.mean(0); out = unit(c - m); cx = np.interp(0, [0], [shape[edge].mean()]); cu = Old(X[front], T[front])(c - out * 2.2)[0]; R, V, F = 8, [], []
        for strand in (0, np.pi):
            o = len(V)
            for i in range(N): a = i * 2 * np.pi * 16 / N + strand; mid = np.array([cx - .3 + rope * .55 * np.sin(a), *(c[i] + out[i] * rope * .55 * np.cos(a))]); V += [(mid + rope * .72 * (np.cos(b) * np.array([0, *out[i]]) + np.sin(b) * np.array([1., 0, 0])), cu[i]) for b in np.arange(R) * 2 * np.pi / R]
            F += [f for i in range(N) for j in range(R) for a, b, d, e_ in [(o + i * R + j, o + i * R + (j + 1) % R, o + (i + 1) % N * R + j, o + (i + 1) % N * R + (j + 1) % R)] for f in ((a, b, d), (b, e_, d))]
        V, U = np.array([v for v, _ in V]), [u for _, u in V]; F = np.array(F); g = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); i = F[:, 0] // R % N; strand = F[:, 0] // (R * N); a = i * 2 * np.pi * 16 / N + strand * np.pi; mid = np.c_[cx - .3 + rope * .55 * np.sin(a), c[i] + out[i] * (rope * .55 * np.cos(a))[:, None]]
        if ((V[F].mean(1) - mid) * g).sum() < 0: F = F[:, ::-1]
        put(q, B, bone, V, U, F, .4)
    def draw(Q):
        y, z = Q[..., 1], Q[..., 2]; d = shapely.distance(line, shapely.points(Q[..., 1:])); N_ = kalums.noise; f = 1 + .05 * N_(y * 2.5, z * 2.5) + .05 * N_(y * 7, z * 7 + 3)
        if boards:
            b = np.floor((z - z0) / (z1 - z0) * boards); f = 1 + .13 * N_(y * .12 + b * 13, z * 2.2) + .10 * N_(y * .3 + b * 7, z * 5.5) + .05 * N_(y * 1.2, z * 9) + .10 * np.sin(b * 2.4); f *= 1 - .6 * np.exp(-(np.abs(z[..., None] - np.array(joints)).min(-1) / .22) ** 2)
        elif rope: r = np.hypot(y, z - (z0 + z1) / 2); a = (z - (z0 + z1) / 2) / (r + .5); f = 1 + .07 * N_(r * 7, a * 2 + 5) + .05 * N_(r * 16, a * 5 + 19)
        else: f += .28 * look(H, place(Q).reshape(-1, 2)).reshape(y.shape)
        if w: iron = d < w; f = np.where(iron, .92 + .07 * N_(y * 3, z * 3) + .22 * np.exp(-((d - w * .45) / .5) ** 2), f) - .34 * np.exp(-((d - w - .25) / .35) ** 2)
        return f
    A = np.concatenate([X[front][:, :, 1:], np.ones((front.sum(), 3, 1))], 2).reshape(-1, 3); K = np.linalg.lstsq(A, T[front].reshape(-1, 2), rcond=None)[0]; place = lambda Q: np.clip(Q[..., 1:] @ K[:2] + K[2], 0, 1)
    if studs:       # the painted nails of the rim, made real: how many, how far from the middle of the picture, how big
        back_ = np.linalg.inv(K[:2]); o = Old(X[front], T[front])
        for i in range(studs[0]): a = i * 2 * np.pi / studs[0]; c = (np.array([.5 + studs[1] * np.cos(a), .5 + studs[1] * np.sin(a)]) - K[2]) @ back_; i = np.argmin(((pts - c) ** 2).sum(1)); dome(q, B, bone, np.array([x[i] - .1, *c]), studs[2], studs[2] * .8, lambda p: o((c + (p - c) * .3)[None])[0][0], sides=14, rows=4, flange=.45)
    nails = []
    if boards:      # the heads of the nails that hold the boards on the rim
        for s in np.linspace(0, line.length, 21)[:-1]: p = np.array(line.interpolate(s).coords[0]); p = p + unit(np.array(S.centroid.coords[0]) - p) * w * .5; i = np.argmin(((pts - p) ** 2).sum(1)); nails.append((x[i], *p))
        for c in nails: dome(q, B, bone, np.array(c) + [-.15, 0, 0], .55, .5, t[np.argmin(((pts - c[1:]) ** 2).sum(1))], sides=7, rows=2)
    return draw


def outline(im, X, T, soft=.7, small=6):
    """The outline of what is not clear in the picture, in the places (y, z) of the shield: what the old faces (corners X, picture places T) show of it."""
    A = np.asarray(im)[..., 3] > 128; h, w = A.shape; runs = []
    for j, row in enumerate(A):
        k = np.flatnonzero(np.diff(np.r_[0, row.astype(int), 0])); runs += [shapely.box(a, j, b, j + 1.01) for a, b in zip(k[::2], k[1::2])]
    S = unary_union(runs).buffer(soft * 2).buffer(-soft * 4).buffer(soft * 2).simplify(.35); S = S.union(shapely.box(-9, -9, w + 9, h + 9).difference(shapely.box(0, 0, w, h)).intersection(S.buffer(3))); bits = []
    for x, t in zip(X[:, :, 1:], T * [w, h]):
        D, E = np.array([t[1] - t[0], t[2] - t[0]]), np.array([x[1] - x[0], x[2] - x[0]])
        if abs(np.linalg.det(D)) < 1e-6 or abs(np.linalg.det(E)) < 1e-3: continue
        M = np.linalg.inv(D) @ E; bits.append(shapely.transform(S.intersection(Polygon(t).buffer(1e-6)), lambda p, t=t, M=M, x=x: (p - t[0]) @ M + x[0]).buffer(.06, join_style=2))
    S = unary_union(bits).buffer(.25).buffer(-.55).buffer(.25).simplify(.04); return [Polygon(g.exterior, [r for r in g.interiors if Polygon(r).area > 2.5]) for g in getattr(S, 'geoms', [S]) if g.area > small]


def plate(q, B, bone, X, T, S, H, high, thick, step=1.3, edge=.5, tube=None, lift=0., smooth=60, flip=False, **_):
    """A plate with its holes: the front dished like the old faces, what the picture shows stands out, a worn edge, a wall and a back.
    tube: (height, width) makes it round like a cast frame; flip: it looks backwards (X is given mirrored)."""
    emit = lambda P, U, F, c=.86: put(q, B, bone, np.asarray(P) * [-1, 1, 1] if flip else P, U, np.asarray(F)[:, ::-1] if flip else F, c)
    rings = lambda g: [r for p in getattr(g, 'geoms', [g]) if not p.is_empty for r in (p.exterior, *p.interiors)]; border = [walk(r, step) for r in rings(S)]; pts = [p for r in border for p in r] + [p for d in (.45, 1.1) for r in rings(S.buffer(-d, join_style=2)) if r.length > step * 3 for p in walk(r.simplify(.05), step)]; y0, z0, y1, z1 = S.bounds
    grid = np.array([(y + (j % 2) * step / 2, z) for j, z in enumerate(np.arange(z0, z1, step * .87)) for y in np.arange(y0, y1, step)]); inner = S.buffer(-1.1 - step * .5); keep = grid[shapely.contains_xy(inner, *grid.T)] if not inner.is_empty else grid[:0]; pts = np.array(pts + list(keep)); _, one = np.unique(pts.round(3), axis=0, return_index=True); pts = pts[np.sort(one)]
    mesh = lambda p: (lambda t: t[shapely.contains_xy(S.buffer(.01), *p[t].mean(1).T)])(delaunay(p)); tri = mesh(pts); o = Old(X, T); t, x = o(pts); e = np.unique(np.sort(np.concatenate([tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]]), 1), axis=0); deg = np.maximum(np.bincount(e.ravel(), minlength=len(pts)), 1)
    for _ in range(int(smooth / step ** 2)): x = .4 * x + .6 * (np.bincount(e[:, 0], x[e[:, 1]], len(pts)) + np.bincount(e[:, 1], x[e[:, 0]], len(pts))) / deg
    far = shapely.distance(S.boundary, shapely.points(pts)); low = x - thick; x = x + lift + high * look(H, t) * np.clip(far / 1.1, 0, 1) - edge * (1 - np.clip(far / 1.1, 0, 1)) ** 2
    if tube: x = x + tube[0] * np.sqrt(np.clip(1 - (1 - np.clip(far / tube[1], 0, 1)) ** 2, 0, 1))
    low = low - (tube[0] * .5 if tube else 0)
    turn = lambda P, F, way: np.where(((np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])[:, 0] > 0) == way)[:, None], F, F[:, ::-1]); P = np.c_[x, pts]; emit(P, t, turn(P, tri, True), .35)
    back = np.array([p for r in border for p in r] + list(keep[::4])); _, one = np.unique(back.round(3), axis=0, return_index=True); back = back[np.sort(one)]; near = np.array([np.argmin(((pts - p) ** 2).sum(1)) for p in back]); P2 = np.c_[low[near], back]; emit(P2, t[near], turn(P2, mesh(back), False), .7); at = {tuple(p): i for i, p in enumerate(pts.round(3))}
    for r in border:
        k = [at[tuple(np.round(p, 3))] for p in r]; L = len(k); W = np.r_[P[k], np.c_[low[k], pts[k]]]; U = np.r_[t[k], t[k]]; F = np.array([f for i in range(L) for f in ((i, (i + 1) % L, i + L), ((i + 1) % L, (i + 1) % L + L, i + L))]); g = np.cross(W[F[:, 1]] - W[F[:, 0]], W[F[:, 2]] - W[F[:, 0]]); c = W[F].mean(1) + unit(g + 1e-9) * .05; emit(W, U, F[:, ::-1] if shapely.contains_xy(S, c[:, 1], c[:, 2]).mean() > .5 else F)


def feather(q, B, bone, X, T, hub, arch, fold):
    """A flat card with a feather: it bows forward like a wing and is folded along its rib."""
    P, U, F = fine(X, T, 9); mid = X.reshape(-1, 3).mean(0); ax = unit((mid - hub)[1:]); side = np.array([-ax[1], ax[0]]); a, b = (P - hub)[:, 1:] @ ax, (P - mid)[:, 1:] @ side; a = (a - a.min()) / np.ptp(a); b = b / max(np.abs(b).max(), 1e-6)
    P = P.copy(); P[:, 0] += arch * np.sin(np.pi * np.clip(a * 1.15, 0, 1)) - arch * .9 * a ** 3 - fold * np.abs(b) ** 1.5 + .35 * np.sin(b * 14 + a * 5) * a; put(q, B, bone, P, U, F, .2)


def sharp(im, H, k, gain=.25, tone=1., crisp=45):
    """A cut-out picture made whole and finer: its colours run out over the clear dots, hollows are darker and rims lighter."""
    A = np.asarray(im.convert('RGBA'), float); seen = A[..., 3] > 200; C = Image.fromarray(kalums.grow(A[..., :3], seen, max(im.size)).clip(0, 255).astype('uint8')); w, h = im.size[0] * k, im.size[1] * k; a = np.asarray(C.resize((w, h), Image.BICUBIC).filter(ImageFilter.UnsharpMask(k * 1.1, crisp, 0)), float)
    v, u = (np.mgrid[:h, :w] + .5) / [[[h]], [[w]]]; f = 1 + gain * look(H, np.c_[u.ravel(), v.ravel()]).reshape(h, w) + .08 * kalums.noise(u * 60, v * 110) + .07 * kalums.noise(u * 150, v * 280 + 9); a = a * f[..., None]; S = np.asarray(Image.fromarray(seen).resize((w, h))); return Image.fromarray((a * tone * A[seen][:, :3].mean() / a.clip(0, 255)[S].mean()).clip(0, 255).astype('uint8'))      # as light as the old one


def dome(q, B, bone, c, r, h, uv, sides=20, rows=6, flange=0.):
    """A round head on the face; uv: one place of the picture, or a function of (y, z)."""
    a = np.arange(sides) * 2 * np.pi / sides; prof = [(r + flange, -.4), (r + flange, .35), (r + .1, .45)] if flange else []; prof += [(r * np.cos(k), h * np.sin(k) + (.45 if flange else 0)) for k in np.linspace(0, np.pi / 2, rows + 1)[:-1]]; P = [(c[0] + b, c[1] + s * np.cos(k), c[2] + s * np.sin(k)) for s, b in prof for k in a] + [(c[0] + h + (.45 if flange else 0), c[1], c[2])]; L = len(prof); F = [f for i in range(L - 1) for j in range(sides) for k, l in [(i * sides + j, i * sides + (j + 1) % sides)] for f in ((k, l, l + sides), (k, l + sides, k + sides))] + [((L - 1) * sides + j, (L - 1) * sides + (j + 1) % sides, L * sides) for j in range(sides)]
    P = np.array(P); T = np.array([uv(p[1:]) for p in P]) if callable(uv) else np.tile(uv, (len(P), 1)); put(q, B, bone, P, T, F, .6)


def horn(q, B, bone, X, T, lean, thin=1., sides=12, rows=9):
    """A pyramid made a horn: round at the foot, curved, to the same point."""
    V = np.unique(X.reshape(-1, 3).round(2), axis=0); tip = V[V[:, 0].argmax()]; foot = V[V[:, 0] < tip[0] - 1]; c = foot.mean(0); r = np.ptp(foot[:, 1:], axis=0) / 2 * .8 * thin; out = np.array([0, *lean]); P, U = [], []; a = np.arange(sides + 1) * 2 * np.pi / sides; old = Old(X, T)
    for k in np.linspace(0, 1, rows): m = c + (tip - c) * k + out * np.sin(np.pi * k) * r.max() * .28; s = (1 - k) ** .8 * (1 + .05 * np.cos(k * 40)) + .02; p = np.c_[np.full(len(a), m[0]), m[1] + r[0] * s * np.cos(a), m[2] + r[1] * s * np.sin(a)]; P += list(p); U += list(old(np.c_[c[1] + (p[:, 1] - m[1]) * .8 + (tip - c)[1] * k, c[2] + (p[:, 2] - m[2]) * .8 + (tip - c)[2] * k])[0])
    w = sides + 1; F = np.array([f for i in range(rows - 1) for j in range(sides) for k in [i * w + j] for f in ((k, k + 1, k + w + 1), (k, k + w + 1, k + w))]); P = np.array(P); put(q, B, bone, P, U, F, .5)


def make(content, out, k):
    src, folder = os.path.join(content, ITEM, k), os.path.join(out, ITEM, k); os.makedirs(folder, exist_ok=True); name = next(f for f in os.listdir(src) if f.lower().endswith('.bmd')); m = bmd.load(os.path.join(src, name)); B = [np.array(b) for b in detail.pose(m)]; hub = np.mean([B[v[0]][:3] @ [*v[2:5], 1] for v in m.meshes[0].v], 0); w = dict(TABLE[k]); small = w.pop('small', None); fine, broad = w.pop('fine', 1.4), w.pop('broad', 9.); tell = []
    for count, q in enumerate(m.meshes):
        if 'plate' in w:
            if w['plate'].get('all') and not q.file.lower().endswith('.tga'): rounder(m, q); continue      # the lit cloth in the frame stays
            p = w['plate']; base = q.file.rsplit('.', 1)[0]; clear = q.file.lower().endswith('.tga'); im = picture(src, base, clear); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); parts = sorted(apali.pieces(q, P), key=len)[::-1]; new = sub(q, []); new.v, new.n, new.t, new.f = [], [], [], []; own = 'own' + name[:-4].lower() + 'abc'[count] * (count > 0)
            if clear: im = Image.fromarray(np.asarray(im.convert('RGBA'))); H = relief(Image.fromarray(kalums.grow(np.asarray(im, float)[..., :3], np.asarray(im)[..., 3] > 200, 40).clip(0, 255).astype('uint8')), fine, broad)
            else: H = relief(im, fine, broad)
            for i, fs in enumerate(parts):
                X, T = np.array([P[list(f[0][:3])] for f in fs]), np.array([[q.t[a][:2] for a in f[2][:3]] for f in fs]); bone = q.v[fs[0][0][0]][0]
                if clear and p.get('feathers'): feather(new, B, bone, X, T, hub, *p['feathers']); tell.append('feather'); continue
                n = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); n = n[:, 0] / np.maximum(np.linalg.norm(n, axis=1), 1e-9); front, back = n > .25, n < -.25
                if clear and (i == 0 or p.get('all')):
                    cut = outline(kalums.leaf(im), X[front], T[front]); [plate(new, B, bone, X[front], T[front], S, H, **p) for S in cut]; tell.append(f'plate {len(cut)}, {sum(len(S.interiors) for S in cut)} holes'); m1 = [-1, 1, 1]
                    if p.get('all') and back.any(): X2, T2 = X[back][:, ::-1] * m1, T[back][:, ::-1]; cut = outline(kalums.leaf(im), X2, T2); [plate(new, B, bone, X2, T2, S, H, flip=True, **{**p, 'step': p['step'] * 1.4}) for S in cut]; tell.append(f'back {len(cut)}')
                    if p.get('all') and (~front & ~back).any(): add(new, rounder(m, sub(q, [f for f, a, b in zip(fs, front, back) if not a and not b]))); tell.append('sides')
                    continue
                x = rounder(m, sub(q, fs)); w.get('deep') and swell(x, B, H, {None: w['deep']}, 2.6, 3, where=thick(X)); add(new, x); tell.append('rest')
            q.v, q.n, q.t, q.f = new.v, new.n, new.t, new.f
            if clear and p.get('feathers'): mufiles.write(kalums.leaf(im), os.path.join(folder, own + '.ozt')); q.file = own + '.tga'; continue
            z = next(z for z in (16, 8, 4, 2, 1) if im.size[0] * im.size[1] * z * z <= 2 ** 19); mufiles.write(sharp(im, H, z, p['gain'], w.get('tone', 1.), p.get('crisp', 45)), os.path.join(folder, own + '.ozj')); q.file = own + '.jpg'; continue
        im = picture(src, q.file.rsplit('.', 1)[0]); H = relief(im, fine, broad); P = np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v]); parts = sorted(apali.pieces(q, P), key=len)[::-1]; new = sub(q, []); new.v, new.n, new.t, new.f = [], [], [], []; paint = []; middle = None
        for i, fs in enumerate(parts):
            X, T = np.array([P[list(f[0][:3])] for f in fs]), np.array([[q.t[a][:2] for a in f[2][:3]] for f in fs]); bone = q.v[fs[0][0][0]][0]; face = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0])[:, 0] > 0
            if i == 0:
                draw = shell(new, B, bone, X, T, H, **w); middle = X.reshape(-1, 3).mean(0); tell.append('shell')
                if small == 'boss': c0 = middle[1:]; draw.skip = lambda Q: np.hypot(Q[..., 1] - c0[0], (Q[..., 2] - c0[1] + 3) * .85) < 17.5
                paint.append((T[face], X[face], draw)); continue
            paint.append((T, X, lambda Q: 1 + .06 * kalums.noise(Q[..., 1] * 2, Q[..., 2] * 7) + .05 * kalums.noise(Q[..., 1] * 9, Q[..., 2] * 9)))
            if small == 'boss': c = X.reshape(-1, 3); foot = c[c[:, 0] < c[:, 0].max() - 2]; r = np.ptp(foot[:, 1:], axis=0).max() / 2; o = Old(X, T); mid = foot.mean(0); mid = np.array([np.sort(c[:, 0])[-1] - 6.6, *((foot.min(0) + foot.max(0)) / 2)[1:]]); dome(new, B, bone, mid, r * .92, 6., lambda p: o((mid[1:] + (p - mid[1:]) * .72)[None])[0][0], flange=1.9, sides=26); [dome(new, B, bone, mid + [.3, np.cos(a) * r * 1.03, np.sin(a) * r * 1.03], .5, .5, o((mid[1:] + np.array([np.cos(a), np.sin(a)]) * r * .5)[None])[0][0], sides=7, rows=2) for a in np.arange(8) * np.pi / 4]
            else: horn(new, B, bone, X, T, unit(X.reshape(-1, 3).mean(0)[1:] - middle[1:] + 1e-6) if small == 'horn' else np.zeros(2), .9 if small == 'spike' else 1.)
            tell.append(small)
        q.v, q.n, q.t, q.f = new.v, new.n, new.t, new.f; z = next(z for z in (16, 8, 4, 2, 1) if im.size[0] * im.size[1] * z * z <= 2 ** 19); own = 'own' + name[:-4].lower(); mufiles.write(kalums.paint(im, paint, (im.size[0] * z, im.size[1] * z)), os.path.join(folder, own + '.ozj')); q.file = own + '.jpg'
    bmd.save(m, os.path.join(folder, name)); print(k, {t: tell.count(t) for t in tell}, [(q.file, len(q.v), len(q.f)) for q in m.meshes])


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for k in sys.argv[3:] or TABLE: make(content, out, k)
