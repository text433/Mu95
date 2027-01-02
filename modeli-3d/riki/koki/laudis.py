"""laudis.py <Content> <out Content> [folder ...]: the people of the towns (npc/), whose folds, chains, cords and fur were only painted.

The skirts and robes get real folds (FOLDS, the way of muskuli.py: the light of the picture stands out, the dark goes in), Izabel's belt is a chain of round
links, Pasi's cords are twisted ropes with gold beads, Zienna's collar is fur of single strands and the harp of Elf Lala is carved and has round strings.
Every point stays on its bone and on its place in the picture, so the movements and the colours do not change.  Faces and bodies stay as they were.
New picture: npc/246-WeaponsMerchantZienna/ownziennafur.ozt.
"""
import copy, glob, os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from apali import pieces
from celms import Skin
from muskuli import relief, swell
from smede import add
from zimes import smooth
unit = detail.unit

# picture: the cloth in it (left, top, right, bottom), how deep, the longest edge, how often cut, blur of the fold, blur of the surroundings, how strong the light is
FOLDS = {
    '235-SebinaThePriest': {'sebina': (((.53, .28, .74, 1.1), (.74, .28, 1.03, 1.1)), 2.2, 4.2, 3, 2.6, 16., 20.)},
    '237-Charon': {'npc': (((.155, .12, .41, 1.1), (.55, .2, .80, 1.1), (.80, .28, 1.03, 1.1)), 2.4, 5., 3, 2.6, 16., 20.)},
    '245-WizardIzabel': {'snows': (((.72, .17, 1.03, .93),), 1.5, 3.8, 3, 2.2, 12., 12.)},
    '254-PasiTheMage': {'science': (((-.03, .36, .54, .97), (.52, .22, 1.03, .76)), 1.9, 4., 3, 2.4, 14., 16.)},
    '253-PotionGirlAmy': {'girl_a': (((-.03, .5, .67, 1.1),), 2.2, 3.6, 3, 2.8, 16., 18.), 'girl_b': (((-.03, .58, .74, 1.1),), 2.2, 3.6, 3, 2.8, 16., 18.)},
}


def picture(content, folder, name, kind='.ozj'):
    for d in (folder, '_shared', *sorted(os.listdir(os.path.join(content, 'npc')))):
        for f in glob.glob(os.path.join(content, 'npc', d, '*')):
            if os.path.basename(f).lower() == name + kind: return mufiles.read(f)
    raise FileNotFoundError(name)


def space(q, B): return np.array([B[v[0]][:3] @ [*v[2:5], 1] for v in q.v])


def sub(q, faces):
    """These faces as a part of their own."""
    x = copy.copy(q); x.v, x.n, x.t, x.f = [], [], [], []; M = {}, {}, {}
    def take(k, i, src, dst):
        if i not in M[k]: M[k][i] = len(dst); dst.append(src[i])
        return M[k][i]
    for f in faces: x.f.append((tuple(take(0, i, q.v, x.v) for i in f[0][:3]), tuple(take(1, i, q.n, x.n) for i in f[1][:3]), tuple(take(2, i, q.t, x.t) for i in f[2][:3]), b''))
    return x


def folds(q, B, H, rule):
    """Only the cloth of the picture gets folds; to the edge of the cloth they fade, and nothing else is cut or moved."""
    boxes, deep, limit, times = rule[:4]; y, x = (np.mgrid[:256, :256] + .5) / 256; fade = np.zeros((256, 256))
    for l, t, r, b in boxes: fade = np.maximum(fade, np.clip(np.minimum(x - l, r - x) / .03, 0, 1) * np.clip((y - t) / .08, 0, 1) * np.clip((b - y) / .01, 0, 1))
    key = lambda v, u: (v[0], *np.round(v[2:5], 2), *np.round(u[:2], 3)); old = {key(q.v[i], q.t[k]): q.n[j] for f in q.f for i, j, k in zip(*f[:3]) for i, j, k in [(i, j, k)]}
    swell(q, B, H * fade, {None: deep}, limit, times, tuple({v[0] for v in q.v}), flat=.05); dark = lambda u: abs((H * fade)[min(int(u[1] % 1 * 256), 255), min(int(u[0] % 1 * 256), 255)]) < .05
    q.n = [old.get(key(v, u), n) if dark(u) else n for v, n, u in zip(q.v, q.n, q.t)]                                                      # what did not move keeps its light


def cords(q, B):
    """Pasi: the strip of the picture shows two cords beside each other; it runs from row to row of two points, over several bones."""
    P = space(q, B); link, row, tv = {}, {}, {}
    for i, j in ((i, j) for i in range(len(q.f)) for j in range(i) if len(set(q.f[i][0][:3]) & set(q.f[j][0][:3])) == 2):
        uv = {a: q.t[t][:2] for f in (q.f[i], q.f[j]) for a, t in zip(f[0][:3], f[2][:3])}; ends = []
        c = [a for a in q.f[i][0][:3] if a in q.f[j][0][:3]]
        if (uv[c[0]][1] > .5) == (uv[c[1]][1] > .5) or sorted(uv[a][1] > .5 for a in uv) != [False, False, True, True] or sorted(uv[a][0] > .5 for a in uv) != [False, False, True, True]: continue
        for side in (0, 1):
            r = sorted((a for a in uv if (uv[a][1] > .5) == side), key=lambda a: uv[a][0]); k = frozenset(r); ends.append(k); row[k] = r; tv[k] = uv[r[0]][1]
        link.setdefault(ends[0], []).append(ends[1]); link.setdefault(ends[1], []).append(ends[0])
    q.v, old = q.v, q.v; paths, seen = [], set()
    for start in sorted(link, key=lambda k: len(link[k])):
        if start in seen: continue
        way = [start]; seen.add(start)
        while True:
            to = [k for k in link[way[-1]] if k not in seen]
            if not to: break
            way.append(to[0]); seen.add(to[0])
        if len(way) > 1: paths.append(way)
    q.v, q.n, q.t, q.f = [], [], [], []
    for way in paths:
        L, R = (np.array([P[row[k][j]] for k in way]) for j in (0, -1)); wide = np.linalg.norm(R - L, axis=1).mean(); long = np.linalg.norm(np.diff((L + R) / 2, axis=0), axis=1).sum(); n = max(12, int(long / 2.4)); at = np.linspace(0, len(way) - 1, n); bone = [old[row[way[int(round(x))]][0]][0] for x in at]; v = np.interp(at, range(len(way)), [tv[k] for k in way])
        for c, u in ((.16, .22), (.80, .745)):
            line = smooth(L + (R - L) * c, n); along = np.array([unit(d) for d in np.gradient(line, axis=0)]); a = np.arange(7) / 6 * 2 * np.pi; x = unit(np.cross(along[0], (.3, .2, 1))); first = len(q.v)
            for i, (p, d) in enumerate(zip(line, along)):
                x = unit(x - d * (x @ d)); y = np.cross(d, x); bead = max(np.clip(1 - abs(v[i] - b) / .07, 0, 1) for b in ((.17, .80) if c < .5 else (.17, .45, .83))); r = min(wide * .13, 1.35); R_, o = B[bone[i]][:3, :3], B[bone[i]][:3, 3]
                for b in a: e = np.cos(b) * x + np.sin(b) * y; k = r * (.78 + .34 * abs(np.cos(b - i * .62)) * (1 - bead) + .62 * bead ** .5); q.v.append((bone[i], 0, *(R_.T @ (p + e * k - o)))); q.n.append((bone[i], 0, *(R_.T @ e), 0, 0)); q.t.append((float(u + .07 * np.cos(b)), float(v[i])))
            for i in range(n - 1):
                for j in range(6): k = first + i * 7 + j; q.f += [((k, k + 1, k + 8),) * 3 + (b'',), ((k, k + 8, k + 7),) * 3 + (b'',)]
    return len(paths)


def fur_picture(content):
    """Single strands, gold at the root and pale at the tip, in the colours of the old picture."""
    o = np.asarray(picture(content, '246-WeaponsMerchantZienna', 'snow_girl02', '.ozt').convert('RGBA'), float); rg = np.random.default_rng(5); S = 256; C = np.zeros((S, S, 3)); A = np.zeros((S, S)); rows = []
    for y in range(len(o)): w = o[y, :, 3] > (190 if (o[y, :, 3] > 190).sum() > 2 else 60); rows.append(o[y][w][:, :3].mean(0) if w.any() else None)
    first = next(r for r in rows if r is not None); rows = np.array([first if r is None else r for r in rows]); ramp = np.array([np.interp(np.linspace(0, len(rows) - 1, S), range(len(rows)), rows[:, k]) for k in range(3)]).T; C[:] = ramp[:, None]
    for i in range(260):
        x0 = rg.uniform(.12, .88) * S; lean = (x0 / S - .5) * 120 + rg.normal(0, 16); top = rg.uniform(4, 110) if i > 60 else rg.uniform(90, 170); bend = rg.normal(0, 12); light = rg.uniform(.72, 1.22); w0 = rg.uniform(2.2, 4.4); y = np.arange(int(top), S); f = (S - y) / (S - top); x = x0 + lean * f + bend * f ** 2; w = w0 * np.clip(1 - f ** 2.5, .12, 1)
        for yy, xx, ww, ff in zip(y, x, w, f):
            a, b = int(np.floor(xx - ww)), int(np.ceil(xx + ww)) + 1; k = np.arange(max(a, 0), min(b, S)); g = np.clip(ww - abs(k - xx) + .5, 0, 1)
            if len(k): e = light * (1.08 - .28 * (abs(k - xx) / ww) ** 2); C[yy, k] = C[yy, k] * (1 - g[:, None]) + np.clip(ramp[yy] * e[:, None], 0, 255) * g[:, None]; A[yy, k] = np.maximum(A[yy, k], g)
    return Image.fromarray(np.dstack([C, A * 255]).clip(0, 255).astype(np.uint8), 'RGBA')


def fur(q, B, middle):
    """Zienna: every card becomes three bent ones behind each other."""
    P = space(q, B); rg = np.random.default_rng(9); groups = pieces(q, P); old = copy.copy(q); q.v, q.n, q.t, q.f = [], [], [], []
    for g in groups:
        ids = sorted({i for f in g for i in f[0]}); uv = {i: np.array(old.t[t][:2]) for f in g for i, t in zip(f[0], f[2])}; bone = old.v[ids[0]][0]; U = np.array([uv[i] for i in ids]); K = np.c_[np.ones(len(ids)), U, U[:, :1] * U[:, 1:], U[:, :1] ** 2][:, :min(5, len(ids))]; fit = np.linalg.lstsq(K, P[ids], rcond=None)[0]
        at = lambda u, v: np.array([1, u, v, u * v, u * u])[:K.shape[1]] @ fit; c = P[ids].mean(0); out = np.cross(at(1, .5) - at(0, .5), at(.5, 0) - at(.5, 1)); out = unit(out); out *= np.sign(out @ (c - middle)) or 1; light = unit(sum(B[bone][:3, :3] @ old.n[i][2:5] for f in g for i in f[1]))
        for layer in range(3):
            turn, high, off = rg.normal(0, .05), rg.uniform(.86, 1.10), (-1.2, .2, 1.5)[layer]; rows, tex = [], []
            for i in range(6):
                f = i / 5; v = 1 - f * high; rows.append([at(u + turn * f * (1 if layer % 2 else -1), v) + out * (off * (.25 + f) + (.6 + layer * .8) * f * f + np.sin(u * 7 + layer * 2) * .7 * f) for u in np.linspace(0, 1, 7)]); tex.append([(u if layer % 2 else 1 - u, .995 - f * .99) for u in np.linspace(.01, .99, 7)])
            x = copy.copy(q); s = Skin(x, B[bone], bone); s.grid(rows, tex, lambda i, j, p: light); x.n = [(n[0], 0, *(B[bone][:3, :3].T @ unit(light + (B[bone][:3, :3] @ n[2:5]) * .35)), 0, 0) for n in x.n]; add(q, x)


def chain(q, B, im):
    """Izabel: the painted chain lies on the skirt as round links; the line of the chain is the yellow in the picture."""
    a = np.asarray(im.convert('RGB').resize((256, 256)), float); gold = (a[..., 0] > 120) & (a[..., 2] < a[..., 0] * .62); P = space(q, B); faces = [(f, np.array([q.t[i][:2] for i in f[2][:3]])) for f in q.f]; U = np.linspace(.748, .992, 40); mid = []
    for u in U: y = np.flatnonzero(gold[int((.04 + (u - .748) / .245 * .05) * 256):int((.11 + (u - .748) / .245 * .12) * 256), int(u * 256)]); mid.append((int((.04 + (u - .748) / .245 * .05) * 256) + y.mean()) / 256 if len(y) else np.nan)
    mid = np.array(mid); ok = ~np.isnan(mid); line = np.polyval(np.polyfit(U[ok], mid[ok], 2), U); tone = [(x / 256, y / 256) for y, x in np.argwhere(gold[10:45, 192:]) + (10, 192)]; tone = max(tone, key=lambda t: a[int(t[1] * 256), int(t[0] * 256)].sum()); sides = {}
    for u, v in zip(U, line):
        for f, t in faces:
            D = np.array([t[1] - t[0], t[2] - t[0]]).T
            if abs(np.linalg.det(D)) < 1e-7: continue
            x, y = np.linalg.solve(D, np.array([u, v]) - t[0])
            if x < -1e-6 or y < -1e-6 or x + y > 1 + 1e-6: continue
            p = P[list(f[0][:3])]; n = sum(B[q.n[i][0]][:3, :3] @ q.n[i][2:5] for i in f[1][:3]); w = p[0] + x * (p[1] - p[0]) + y * (p[2] - p[0]); sides.setdefault(bool(w[1] > 2), []).append((u, w, unit(n), q.v[f[0][0]][0])); break
    return sides, tone


def belt(q, B, im):
    sides, tone = chain(q, B, im); made = 0
    for run in sides.values():
        W = np.array([w for _, w, _, _ in run]); far = np.r_[0, np.cumsum(np.linalg.norm(np.diff(W, axis=0), axis=1))]
        if len(W) < 6 or far[-1] < 12: continue
        n = max(3, int(round(far[-1] / 2.9)))
        for i in range(n):
            at = lambda d: np.array([np.interp(d, far, W[:, k]) for k in range(3)]); d = far[-1] * (i + .5) / n; c = at(d); j = int(np.argmin(abs(far - d))); N, bone = run[j][2], run[j][3]; go = unit(at(min(d + 1, far[-1])) - at(max(d - 1, 0))); N = unit(N - go * (N @ go)); up = np.cross(N, go); flat = i % 2 == 0; A = up if flat else unit(N * .8 + up * .6); O = np.cross(go, A); c = c + N * (.75 if flat else 1.0)
            t = np.linspace(0, 2 * np.pi, 13); ring = c + np.outer(np.cos(t) * 2.15, go) + np.outer(np.sin(t) * 1.45, A); a = np.arange(6) / 5 * 2 * np.pi; rows, tex = [], []
            for k, p in enumerate(ring): o = unit(np.cos(t[k]) * go * 1.45 + np.sin(t[k]) * A * 2.15); rows.append(p + np.outer(np.cos(a) * .52, o) + np.outer(np.sin(a) * .52, O)); tex.append(np.c_[tone[0] + .004 * np.cos(a), tone[1] + .004 * np.sin(a)])
            x = copy.copy(q); s = Skin(x, B[bone], bone); s.grid(rows, tex, lambda i, j, p: p - ring[i]); add(q, x); made += 1
    return made


def harp(q, B, im):
    """Elf Lala: the strings become round, the frame is carved (one bone)."""
    P = space(q, B); G = pieces(q, P); strings = [g for g in G if len(g) == 2]; cut = [id(f) for g in strings for f in g]; lines = []
    for g in strings:
        ids = sorted({i for f in g for i in f[0]}); t = np.mean([q.t[i][:2] for f in g for i in f[2][:3]], axis=0); lo, hi = P[ids][P[ids][:, 2] < P[ids][:, 2].mean()].mean(0), P[ids][P[ids][:, 2] >= P[ids][:, 2].mean()].mean(0); lines.append((lo, hi, t))
    k = sub(q, [f for f in q.f if id(f) not in cut]); q.v, q.n, q.t, q.f = k.v, k.n, k.t, k.f; H = relief(im.convert('RGB'), 1.6, 9., 26.); swell(q, B, H, {None: 1.25}, 3.6, 4)
    for lo, hi, t in lines:
        x = copy.copy(q); s = Skin(x, B[0], 0); a = np.arange(6) / 5 * 2 * np.pi; s.grid([[p + np.array([np.cos(b), np.sin(b), 0]) * .34 for b in a] for p in (lo, (lo + hi) / 2, hi)], [[(t[0], t[1] + e)] * 6 for e in (-.05, 0, .05)], lambda i, j, p: (p - (lo + hi) / 2) * (1, 1, 0)); add(q, x)


def make(content, folder, path):
    m = bmd.load(path); plain = {q.file.lower(): copy.deepcopy(q) for q in m.meshes}; detail.refine(m); B = [np.array(b) for b in detail.pose(m)]; done = False; key = lambda q: q.file.lower().rsplit('.', 1)[0]
    for q in m.meshes:
        k = key(q)
        if folder[:3] == '245' and k == 'snows': gold = copy.deepcopy(q)
        if k in FOLDS.get(folder, {}): rule = FOLDS[folder][k]; folds(q, B, relief(picture(content, folder, k).convert('RGB'), *rule[4:]), rule); done = True
        if folder[:3] == '245' and k == 'snows': x = copy.deepcopy(gold); n = len(x.f); belt(x, B, picture(content, folder, k)); add(q, sub(x, x.f[n:]))
        if k == 'science02': o = plain[q.file.lower()]; q.v, q.n, q.t, q.f = o.v, o.n, o.t, o.f; cords(q, B); done = True
        if k == 'snow_girl02': fur(q, B, np.array([0., 4., 158.])); q.file = 'ownziennafur.tga'; done = True
        if k == 'hpp': harp(q, B, picture(content, folder, k)); done = True
    return m if done else None


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for folder in sys.argv[3:] or [*FOLDS, '246-WeaponsMerchantZienna', '242-ElfLala']:
        os.makedirs(os.path.join(out, 'npc', folder), exist_ok=True)
        if folder[:3] == '246': mufiles.write(fur_picture(content), os.path.join(out, 'npc', folder, 'ownziennafur.ozt'))
        for path in sorted(glob.glob(os.path.join(content, 'npc', folder, '*.bmd'))):
            m = make(content, folder, path)
            if m: bmd.save(m, os.path.join(out, 'npc', folder, os.path.basename(path))); print(folder, os.path.basename(path), [(q.file, len(q.f)) for q in m.meshes])
