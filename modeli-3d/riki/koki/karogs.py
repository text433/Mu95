"""karogs.py <Content> <out Content>: the flags of Lorencia (StoneWall04, StoneWall06 and the blue banner Curtain01).

The cloth was four flat pieces that folded at hinges.  Now it has thirteen columns, each on a bone of its own whose keys lie on a smooth curve
through the old five, so the flag waves exactly as before but in one bend; it bellies a little between its upper and lower hem.  The pole is round,
with a turned foot and point and three ties.  badge_03 (the rider) is the same picture at 512 x 512: clean edges, weave in the cloth, single
threads in the fringe.  StoneWall06 is the same flag on a stone post.  The banner hangs in folds from loops on its bar; its picture badge_02 (the
laurel) is drawn again at 256 x 512, every leaf by itself.
"""
import copy, os, sys
import numpy as np
from PIL import Image, ImageDraw
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, detail, mufiles
from ozols import MAP, find, same_mean, spread
from celms import Skin
unit = detail.unit
rg = np.random.default_rng(72)


def poses(m, k):
    out = []
    for b in m.bones:
        if b.dummy: out.append(np.eye(4)); continue
        here_ = detail.euler_matrix(np.array(b.act[0][0][k]), np.array(b.act[0][1][k])); out.append(out[b.parent] @ here_ if 0 <= b.parent < len(out) else here_)
    return np.array(out)


def through(K, t):
    i = min(int(t), len(K) - 2); f = t - i; g = lambda j: K[j] if 0 <= j < len(K) else 2 * K[0] - K[1] if j < 0 else 2 * K[-1] - K[-2]; a, b, c, e = g(i - 1), g(i), g(i + 1), g(i + 2)
    return .5 * (2 * b + (c - a) * f + (2 * a - 5 * b + 4 * c - e) * f * f + (3 * b - a - 3 * c + e) * f ** 3)


RIDGE = np.array([[-.08, -1], [.08, 1], [.24, -1], [.43, 1], [.56, -.7], [.70, 1], [.85, -1], [.97, 1], [1.1, -1]])      # the folds of the banner, where its picture has them


def cloth(m, name='badge_03', along=0, per=3, rows=7):
    q = next(q for q in m.meshes if q.file.lower().startswith(name)); uv = {v: q.t[t] for f in q.f for v, t in zip(f[0], f[2])}; order = sorted(uv, key=lambda v: (round(uv[v][along], 2), uv[v][1 - along])); pairs = [order[i:i + 2] for i in range(0, len(order), 2)]; us = [uv[a][along] for a, _ in pairs]      # (top, bottom) of every old column, or (left, right) of every row
    keys = m.actions[0].keys; n = (len(pairs) - 1) * per + 1; S = np.linspace(0, len(pairs) - 1, n); at = lambda B, v: B[q.v[v][0]][:3] @ [*q.v[v][2:5], 1]; tops, lows = np.zeros((keys, n, 3)), np.zeros((keys, n, 3))
    for k in range(keys):
        B = poses(m, k); a, b = np.array([at(B, t) for t, _ in pairs]), np.array([at(B, l) for _, l in pairs])
        for j, s in enumerate(S): tops[k, j], lows[k, j] = through(a, s), through(b, s)
    f = q.f[0]; P0 = {v: at(poses(m, 0), v) for v in uv}; facing = np.cross(P0[f[0][1]] - P0[f[0][0]], P0[f[0][2]] - P0[f[0][0]]); base = len(m.bones); ax = []
    for j in range(n):                                       # a bone for every column
        pos, rot = [], []
        for k in range(keys):
            z = unit(tops[k, j] - lows[k, j]); x = tops[k, min(j + 1, n - 1)] + lows[k, min(j + 1, n - 1)] - tops[k, max(j - 1, 0)] - lows[k, max(j - 1, 0)]; x = unit(x - z * (x @ z)); y = np.cross(z, x); R = np.stack([x, y, z], 1); pos.append(tuple(map(float, tops[k, j]))); rot.append([np.arctan2(R[2, 1], R[2, 2]), np.arcsin(np.clip(-R[2, 0], -1, 1)), np.arctan2(R[1, 0], R[0, 0])])
            if k == 0: ax.append(y)
        rot = np.unwrap(np.array(rot), axis=0); b = bmd.Record(); b.dummy, b.name, b.parent = 0, 'cloth%02d' % j, -1; b.act = [(pos, [tuple(map(float, r)) for r in rot])]; m.bones.append(b)
    way = 1 if np.mean([unit(facing) @ y for y in ax]) > 0 else -1; q.v, q.n, q.t, q.f = [], [], [], []
    for j, s in enumerate(S):
        long = np.linalg.norm(tops[0, j] - lows[0, j]); u = np.interp(s, range(len(us)), us); belly = 2.4 * np.sin(np.pi * min(s / 3.2, 1)) if along == 0 else .5 + 4.2 * (s / (len(us) - 1)) ** .8
        def out(r):                                          # how far the cloth stands out of the plane
            if along == 0: return belly * np.sin(np.pi * r)
            k = np.searchsorted(RIDGE[:, 0], r) - 1; f = (r - RIDGE[k, 0]) / (RIDGE[k + 1, 0] - RIDGE[k, 0]); return belly * (RIDGE[k, 1] + (RIDGE[k + 1, 1] - RIDGE[k, 1]) * (1 - np.cos(np.pi * f)) / 2)
        for i in range(rows):
            r = i / (rows - 1); q.v.append((base + j, 0, 0., float(way * out(r)), float(-long * r))); q.n.append((base + j, 0, *map(float, unit(np.array([0, way, (out(r + .01) - out(r - .01)) / .02 / long]))), 0, 0)); q.t.append((float(u), float(r)) if along == 0 else (float(r), float(u)))
    B = poses(m, 0); P = np.array([at(B, v) for v in range(len(q.v))])
    for j in range(n - 1):
        for i in range(rows - 1):
            k = j * rows + i
            for t in ((k, k + rows, k + rows + 1), (k, k + rows + 1, k + 1)): q.f.append((t if np.cross(P[t[1]] - P[t[0]], P[t[2]] - P[t[0]]) @ facing > 0 else t[::-1],) * 3 + (b'',))


A = np.linspace(0, 2 * np.pi, 13)


def turned(s, to, prof, u=(.12, .88)):
    """a part from the lathe: prof = (height, radius, v of the picture), to = where (x, y, height) is"""
    rows = [np.array([to(np.cos(a) * r, np.sin(a) * r, z) for a in A]) for z, r, _ in prof]; o = np.array(to(0, 0, 0)); way = lambda *p: np.array(to(*p)) - o
    s.grid(rows, [[(u[0] + (u[1] - u[0]) * abs(1 - k / 6), v) for k in range(13)] for _, _, v in prof], lambda i, j, p: way(np.cos(A[j % 13]), np.sin(A[j % 13]), .6 * (prof[max(i - 1, 0)][1] - prof[min(i + 1, len(prof) - 1)][1]) / max(prof[i][1], 1)))


FOOT = [(-.1, 13.4, .06), (1.6, 13.8, .07), (3.2, 12.4, .09), (4.6, 10.2, .10), (8, 8.2, .14), (14, 5.6, .20), (22, 4.0, .28), (27, 3.5, .33), (28, 4.5, .34), (30, 4.6, .36), (31.5, 3.4, .38)]
POINT = [(0, 2.6, .22), (1, 3.9, .21), (3, 4.1, .20), (4.5, 3.0, .19), (7.5, 4.0, .17), (11.5, 5.7, .14), (15, 5.5, .125), (20.5, 3.7, .10), (28.5, 2.0, .07), (36.5, .9, .04), (41.5, .05, .02)]


def pole(m, to):
    s = Skin(next(q for q in m.meshes if q.file.lower().startswith('badge_01')), poses(m, 0)[0])
    for part in (FOOT, [(31.5, 2.7, .78), (60, 2.5, .64), (110, 2.5, .40), (139, 2.5, .25)], [(138.5 + z, r, v) for z, r, v in POINT]): turned(s, to, part, (.57, .94) if part[0][2] == .78 else (.12, .88))
    for z in (95, 113, 131): s.limb(np.array([to(1.3 + np.cos(a) * 4.1, np.sin(a) * 3.3, z + np.sin(a) * .5) for a in A]), [.75] * 13, 5, (.2, .6), (.12, .20))


def stand(m):                                                # the banner's pole with its bar
    s = Skin(next(q for q in m.meshes if q.file.lower().startswith('badge_01')), poses(m, 0)[0]); up = lambda x, y, z: (x, -3.7 + y, z); k = 71.4 / 31.5
    for part in ([((z + .1) * k - .9, r, v) for z, r, v in FOOT], [(71, 2.7, .78), (130, 2.6, .64), (210, 2.6, .40), (284, 2.6, .25)], [(282 + z, r, v) for z, r, v in POINT]): turned(s, up, part, (.57, .94) if part[0][2] == .78 else (.12, .88))
    for w in (-1, 1):
        side = lambda x, y, z: (w * z, .4 + y * w, 278.5 + x)
        for part in ([(0, 2.5, .30), (30, 2.5, .50), (60, 2.5, .78)], [(58 + z * .93, r, v) for z, r, v in POINT]): turned(s, side, part, (.57, .94) if part[0][2] == .30 else (.12, .88))
    for x in (-50, -33, -16.5, 16.5, 33, 50): s.limb(np.array([(x + np.sin(2 * a) * .3, .4 + np.cos(a) * 3.5, 276.9 + np.sin(a) * 4.9) for a in A]), [1.1] * 13, 5, (.2, .6), (.12, .20))      # the loops
    for d in (-1, 1): s.limb(np.array([(d * np.cos(a) * 3.9 + np.sin(a) * 1.5 * d, -1.7 + np.cos(a) * 1.2 + np.sin(a) * 5.0, 278.5 + np.cos(a) * 3.9) for a in A]), [.9] * 13, 5, (.2, .6), (.12, .20))      # tied where they cross


def blur(a, ker):
    n = len(ker) // 2; a = np.pad(np.asarray(a, float), n, 'edge'); a = np.apply_along_axis(np.convolve, 0, a, ker, 'valid'); return np.apply_along_axis(np.convolve, 1, a, ker, 'valid')


def picture(folder):
    im = mufiles.read(find(folder, 'badge_03.OZT')).convert('RGBA'); o = np.asarray(im, float); S = 512; up = lambda a: np.asarray(Image.fromarray(a.astype(np.float32)).resize((S, S), Image.BICUBIC), float); step = lambda a, at, soft: np.clip((a - at) / soft + .5, 0, 1)
    rgb, al = o[..., :3], o[..., 3]; lum = rgb @ (.299, .587, .114); solid = al > 128; dark = solid & (rgb.max(-1) < 70) ; yy, xx = np.mgrid[:64, :64]; inside = (xx > 11) & (xx < 51) & (yy > 7) & (yy < 58); violet = solid & ((rgb[..., 2] > rgb[..., 0] * .8) & ~dark | dark & ~inside); dark = dark & inside; yellow = solid & ~dark & ~violet
    def fill(mask):                                          # the colours of one part, carried on under the others
        w = mask.astype(float); c = rgb * w[..., None]
        for r in (1, 2, 4, 8, 16):
            f = lambda a: blur(a, np.ones(2 * r + 1) / (2 * r + 1)); ww = f(w); cc = np.stack([f(c[..., k]) for k in range(3)], -1); hole = w < .5; ok = hole & (ww > .02); c[ok] = cc[ok] / ww[ok][:, None]; w[ok] = 1
        return np.stack([up(c[..., k]) for k in range(3)], -1)
    soft = lambda m: up(blur(m, np.array([.08, .84, .08]))); y, x = np.mgrid[:S, :S]; weave = 1 + .05 * np.sin(x * 2 * np.pi / 4) * np.sin(y * 2 * np.pi / 4) + .025 * np.sin(x * 2 * np.pi / 4) + rg.normal(0, .022, (S, S)); thread = 1 + .10 * np.sin((x + y) * 2 * np.pi / 9)
    a = fill(yellow) * weave[..., None]; v = step(soft(violet), .5, .22)[..., None]; a = a * (1 - v) + fill(violet) * thread[..., None] * v; ink = step(up(np.where(violet | ~solid, 160, np.minimum(lum, 160.))), 62, 34); ink = np.where(x < S * .83, 1 - ink, 0)[..., None]; a = a * (1 - ink) + np.array([16., 13, 12]) * weave[..., None] * ink
    alpha = step(up(al), 128, 60); edge = 54.6 / 64 * S; fringe = x > edge                     # the fringe: round threads with a knot where they begin
    n = 30; w = S / n; wob = 1.6 * np.sin(x / 9 + np.floor(y / w) * 2.1) * np.clip((x - edge) / 40, 0, 1); d = np.abs(((y + wob) / w) % 1 - .5) * 2; knot = np.exp(-((x - edge - 7) / 4.5) ** 2); tip = S - 3 - 16 * np.abs(np.sin(np.floor(y / w) * 1.7)); body = step(.50 + .28 * knot - d, 0, .16) * (x < tip) ; lit = (1.18 - .75 * d) * (1 + .12 * np.sin((x + y * 1.5) * .9)); tone = o[:, 55:][al[:, 55:] > 128][:, :3].mean(0)
    f = tone * lit[..., None] * 1.05; g = fringe[..., None]; a = np.where(g, f, a); alpha = np.where(fringe, body, alpha); a = np.clip(a, 0, 255); m = (alpha > .5) & ~fringe; old = rgb[:, :54][al[:, :54] > 128].mean(0); a[m] = same_mean(a[m][None], np.full((1, m.sum()), 255.), old)[0]
    return spread(np.concatenate([np.clip(a, 0, 255), alpha[..., None] * 255], -1))


def laurel(folder):
    im = mufiles.read(find(folder, 'badge_02.OZT')).convert('RGBA'); o = np.asarray(im, float); W, H = 256, 512; up = lambda a: np.asarray(Image.fromarray(a.astype(np.float32)).resize((W, H), Image.BICUBIC), float); step = lambda a, at, soft: np.clip((a - at) / soft + .5, 0, 1)
    rgb, al = o[..., :3], o[..., 3]; solid = al > 128; gold = solid & (rgb[..., 0] > rgb[..., 2] + 12) & (np.arange(64)[:, None] > 52); pale = solid & ~gold & (rgb[..., 0] > 84); far = pale | (rgb[..., 0] > .36 * rgb[..., 2] + 8) & (rgb.max(-1) > 70); far = blur(far.astype(float), np.ones(3)) > .5; blue = solid & ~gold & ~far; y, x = np.mgrid[:H, :W]
    def fill(mask):
        w = mask.astype(float); c = rgb * w[..., None]
        for r in (1, 2, 4, 8, 16):
            f = lambda a: blur(a, np.ones(2 * r + 1) / (2 * r + 1)); ww = f(w); cc = np.stack([f(c[..., k]) for k in range(3)], -1); ok = (w < .5) & (ww > .02); c[ok] = cc[ok] / ww[ok][:, None]; w[ok] = 1
        return np.stack([up(c[..., k]) for k in range(3)], -1)
    weave = 1 + .05 * np.sin(x * np.pi / 2) * np.sin(y * np.pi / 2) + .03 * np.sin(y * np.pi / 2) + rg.normal(0, .025, (H, W)); a = fill(blue) * weave[..., None]
    K = 4; to = lambda p: [(float(u) / 490 * W * K, float(v) / 490 * H * K) for u, v in p]; light, dark = Image.new('L', (W * K, H * K)), Image.new('L', (W * K, H * K)); dl, dd = ImageDraw.Draw(light), ImageDraw.Draw(dark)      # silver, and where it lies in shade
    asp = (161 / 490) / (110 / 490)                          # a step down the picture is longer on the cloth than a step across
    def leaf(p, way, long, wide):
        d = way / np.hypot(way[0], way[1] * asp); nrm = np.array([-d[1] * asp, d[0] / asp]); t = np.linspace(0, 1, 9); w = wide * np.sin(np.pi * t ** .8) ** .9; mid = p + np.outer(t, d) * long + np.outer(np.sin(np.pi * t), nrm) * long * .06
        a, b = mid + nrm * w[:, None], mid - nrm * w[:, None]; dl.polygon(to([*a, *b[::-1]]), fill=255); low = b if nrm[1] < 0 else a; dd.polygon(to([*mid, *low[::-1]]), fill=120); dd.line(to(mid[:-1]), fill=210, width=K)
    pts = np.array([[125, 300], [190, 284], [250, 268], [324, 250], [386, 216], [414, 172], [406, 130], [360, 102], [300, 88]], float)
    for side in (1, -1):
        line = np.array([through(pts, t) for t in np.linspace(0, len(pts) - 1.001, 90)]); line[:, 0] = 245 + side * (line[:, 0] - 245); dl.line(to(line), fill=235, width=int(2.6 * K)); dd.line(to(line + [0, 2]), fill=110, width=K)
        for n, i in enumerate(range(27, 88, 6)):
            g = line[min(i + 2, 89)] - line[i - 2]; g = g / np.hypot(g[0], g[1] * asp); nrm = np.array([-g[1] * asp, g[0] / asp]); size = 1 - .025 * n
            for e in (1, -1): leaf(line[i] + g * (2 if e > 0 else 9), g * .86 + nrm * e * .62, 60 * size, 13 * size)
        leaf(line[-1], line[-1] - line[-4], 48, 9)
    L = [np.asarray(q.resize((W, H), Image.BOX), float)[..., None] / 255 for q in (light, dark)]; silver = np.minimum(rgb[pale].mean(0) * 1.42, 246); shade = blur(L[0][..., 0], np.ones(5) / 5); shade = np.roll(shade, (4, 2), (0, 1))[..., None]; cloth_ = a / np.maximum(a.mean((0, 1)), 1)
    a = a * (1 - .45 * shade * (1 - L[0])); fold = np.clip(.55 + .45 * cloth_.mean(-1, keepdims=True), .62, 1.15); a = a * (1 - L[0]) + silver * fold * (1 - .42 * L[1]) * L[0]
    u = (x + .5) / W * 2 - 1; cord = (388 - 73 * np.abs(u) ** 1.25 + 4 * np.exp(-(u / .05) ** 2)) / 490 * H; d = y - cord; r = 4.2; high = (52 - 50 * (np.abs(u) - .42) / .56) / 490 * H; d = np.where(y < .2 * H, np.where((np.abs(u) > .42), y - high, 99), d); twist = .78 + .30 * np.sin((x * 1.1 + d * 1.3) * .95); ca = step(r - np.abs(d), 0, 1.2)[..., None]; sh = np.exp(-((d - 7) / 4) ** 2)[..., None] * .45; a = a * (1 - sh * (1 - ca)); a = a * (1 - ca) + silver * (twist * np.clip(1.12 - .09 * (d + 2) ** 2 / 4, .5, 1.2))[..., None] * fold * ca
    top = 458 / 490 * H; n = 52; w = W / n; col = np.floor((x + .8 * np.sin(y / 7.)) / w); f = np.abs((((x + .8 * np.sin(y / 7.)) / w) % 1) - .5) * 2; tone = fill(gold); band = step(y - top, 0, 1.5)[..., None]; seam = np.exp(-((y - top - 9) / 1.6) ** 2) + np.exp(-((y - top - 1) / 1.6) ** 2); hem = np.where(y < top + 11, 1.08 + .10 * np.sin((x + y) * 1.2) - .35 * seam, (1.22 - .6 * f) * (1 + .08 * np.sin(col * 2.3)))
    a = a * (1 - .4 * np.exp(-((y - top + 3) / 3) ** 2))[..., None]; a = a * (1 - band) + tone * hem[..., None] * weave[..., None] * band
    alpha = step(up(al), 128, 70); al2 = al.copy(); al2[57:] = al[56:57]; wide = step(up(al2), 128, 70); base = up(np.repeat(((al > 128) * np.arange(64)[:, None]).max(0)[None] + 1., 64, 0)) * 8; end = base + 1 + 3.5 * np.sin(col * 2.7) - 1.5; alpha = np.where(y > top - 4, wide * np.where(y < top + 11, 1, step(.86 - f, 0, .3) * (y < end)), alpha)
    a = np.clip(a, 0, 255); k = alpha > .5; old = rgb[solid].mean(0); a[k] = same_mean(a[k][None], np.full((1, k.sum()), 255.), old)[0]
    return spread(np.concatenate([np.clip(a, 0, 255), alpha[..., None] * 255], -1))


if __name__ == '__main__':
    content, out = sys.argv[1:3]; src = os.path.join(content, MAP); folder = os.path.join(out, MAP); os.makedirs(folder, exist_ok=True)
    for name in ('StoneWall04', 'StoneWall06', 'Curtain01'):
        m = bmd.load(find(src, name + '.bmd')); made = os.path.join(here, '..', '..', 'spele', 'Content', MAP, name + '.bmd')
        if name == 'StoneWall06': m.meshes = [next(p for p in bmd.load(made).meshes if p.file == q.file) if q.file == 'tile_01.jpg' else q for q in m.meshes]      # the post from muri.py
        if name == 'Curtain01': cloth(m, 'badge_02', 1, 3, 15); stand(m)
        else: cloth(m); pole(m, (lambda x, y, z: (10 + x, -.2 + y, z)) if name == 'StoneWall04' else lambda x, y, z: (-y, .4 + x, 268.8 + z))
        bmd.save(m, os.path.join(folder, name + '.bmd')); print(name, [(q.file, len(q.v), len(q.f)) for q in m.meshes], 'bones', len(m.bones))
    for name, draw in (('badge_03.OZT', picture), ('badge_02.OZT', laurel)):
        path = find(src, name); mufiles.write(Image.fromarray(draw(src).round().astype(np.uint8), 'RGBA'), os.path.join(folder, os.path.basename(path)))
