"""kalums.py: a sharper picture for a forged item (used by zobeni.py).

The old pictures of weapons are 64 x 16 dots.  The new one has the same layout, so every part keeps its place and its colour, but it is 8 to 16 times finer:
what was round a part in the old picture (grey) no longer bleeds over its edge, and the surface is drawn in by what it is made of:
  steel  strokes of the polishing stone along the blade, grinding marks across the ground edge, a thin light line where the bevel starts, a clean light edge;
  cast   a grained casting: dark in the hollows, worn bright on its rims;
  wrap   a winding of leather, dark between the turns, with its grain.
Each drawing is a factor around 1, so a part stays as light or as dark as it was.
"""
import numpy as np
from PIL import Image, ImageFilter
rng = np.random.RandomState(7); GRID = rng.rand(256, 256)


def noise(x, y):
    a, b = np.floor(x).astype(int), np.floor(y).astype(int); f, g = x - a, y - b; f, g = f * f * (3 - 2 * f), g * g * (3 - 2 * g); v = lambda i, j: GRID[(a + i) % 256, (b + j) % 256]; return ((v(0, 0) * (1 - f) + v(1, 0) * f) * (1 - g) + (v(0, 1) * (1 - f) + v(1, 1) * f) * g) * 2 - 1


def grow(C, M, n):
    """Spread the colours of the masked dots outwards."""
    C, M = C.astype(float).copy(), M.copy()
    for _ in range(n):
        if M.all(): break
        s, k = np.zeros_like(C), np.zeros(M.shape)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                a = np.roll(np.roll(M, dy, 0), dx, 1).astype(float)
                if dy: a[0 if dy > 0 else -1] = 0
                if dx: a[:, 0 if dx > 0 else -1] = 0
                s += np.roll(np.roll(C, dy, 0), dx, 1) * a[..., None]; k += a
        new = ~M & (k > 0); C[new] = s[new] / k[new, None]; M |= new
    return C


def spread(T, X, w, h, pad=0.):
    """For each dot of a w x h picture: is it inside the part (its faces have picture places T and places X), and where on the part is it."""
    M = np.zeros((h, w), bool); Q = np.zeros((h, w, 3)); far = np.full((h, w), -9.)
    for t, x in zip(T * [w, h] - .5, X):
        D = np.array([t[1] - t[0], t[2] - t[0]]).T
        if abs(np.linalg.det(D)) < 1e-6: continue
        lo, hi = np.maximum(np.floor(t.min(0) - 3 - pad), 0).astype(int), np.minimum(np.ceil(t.max(0) + 3 + pad), [w - 1, h - 1]).astype(int)
        if (hi < lo).any(): continue
        gx, gy = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1)); u = np.stack([gx, gy], -1) - t[0]; b = u @ np.linalg.inv(D).T; b = np.concatenate([1 - b.sum(-1, keepdims=True), b], -1); tall = [abs(np.linalg.det(D)) / max(np.linalg.norm(t[(i + 1) % 3] - t[(i + 2) % 3]), 1e-6) for i in range(3)]; d = (b * tall).min(-1); s = np.s_[lo[1]:hi[1] + 1, lo[0]:hi[0] + 1]; better = d > far[s]; far[s] = np.where(better, d, far[s]); Q[s] = np.where(better[..., None], b @ x, Q[s])
    return far > -.5 - pad, far, Q


def clean(im, T, X, w, h, skip=None, crisp=170, rim=.6):
    """The colours of one part, as if it filled the whole picture."""
    A = np.array(im.convert('RGB'), float); M, far, Q = spread(T, X, *im.size); deep = far > rim        # the dots on the border are half background
    if skip:        # something else was painted there: fill it from the left and the right
        gone = skip(Q) & M; deep &= ~gone
        for y in np.nonzero(gone.any(1))[0]:
            ok = np.nonzero(deep[y])[0]
            if len(ok) > 1: A[y, gone[y]] = np.stack([np.interp(np.nonzero(gone[y])[0], ok, A[y, ok, i]) for i in range(3)], 1); deep[y] |= gone[y]
    if deep.sum() < 6: deep = far > 0
    if deep.sum() < 3: deep = M
    C = np.clip(grow(A, deep, max(im.size)), 0, 255).astype('uint8'); k = w / im.size[0]; lo, hi = (np.asarray(Image.fromarray(C).filter(f(3)).resize((w, h), Image.BICUBIC), float) for f in (ImageFilter.MinFilter, ImageFilter.MaxFilter)); return np.clip(np.asarray(Image.fromarray(C).resize((w, h), Image.BICUBIC).filter(ImageFilter.GaussianBlur(k * .35)).filter(ImageFilter.UnsharpMask(k * .9, crisp, 0)), float), lo - 4, hi + 4)        # never brighter or darker than the old dots around


def leaf(im, k=4):
    """A cut-out picture, finer, with a smooth outline."""
    A = np.asarray(im.convert('RGBA'), float); w, h = im.size; k = max(1, min(k, 512 // max(w, h))); C = grow(A[..., :3], A[..., 3] > 128, 12); up = lambda a: np.asarray(Image.fromarray(np.clip(a, 0, 255).astype('uint8')).resize((w * k, h * k), Image.BICUBIC).filter(ImageFilter.GaussianBlur(k * .45)), float); a = np.clip((up(A[..., 3]) - 128) * k * .8 + 128, 0, 255); return Image.fromarray(np.concatenate([up(C), a[..., None]], 2).round().astype('uint8'), 'RGBA')


def steel(Q, rim, bevel, groove):
    """rim: how far a dot is from the cutting edge; groove: depth of the fuller there, 0..1, and the slope of it."""
    y, z = Q[..., 1], Q[..., 2]; f = 1 + .07 * noise(y * .10 + 9, z * 7) + .05 * noise(y * .22, z * 15 + 40) + .05 * noise(y * .05 + 30, z * 2.2)
    g = np.clip(1 - (rim - bevel) / .25, 0, 1); f = f * (1 - g) + g * (1.05 + .10 * noise(y * 5 + z * 2.5, z * .5) + .05 * noise(y * 11 + z * 5, z))
    line = lambda d, r: np.exp(-(d / r) ** 2); f += .26 * line(rim - bevel, .16) - .17 * line(rim - bevel - .34, .20) + .30 * line(rim, .30); deep, slope = groove; f *= 1 - .22 * deep; f += .24 * np.clip(slope, -1, 1)
    nick = (noise(y * .9 + 70, z * .9) > .86) & (rim < bevel); return np.where(nick, f * .93, f)


def cast(Q, rim, H):
    y, z = Q[..., 1], Q[..., 2]; f = 1 + .08 * noise(y * 3, z * 3) + .07 * noise(y * 7 + 5, z * 7) + .05 * noise(y * 15, z * 15); f += .22 * np.exp(-((rim - .35) / .22) ** 2) - .16 * np.exp(-((rim - .9) / .3) ** 2); return f * (1 + .30 * H)


def rod(Q):
    y, z = Q[..., 1], Q[..., 2]; return 1 + .10 * noise(y * .35, z * 6) + .07 * noise(y * .9 + 20, z * 14) + .05 * noise(y * 6, z * 5)


def wrap(Q, turn):
    y, z = Q[..., 1], Q[..., 2]; f = .74 + .38 * np.abs(np.sin(turn)) ** .6; return f + .07 * noise(y * 4, z * 4) + .06 * noise(y * 10 + 3, z * 9)


def paint(im, parts, size):
    """parts: (T, X, factor function of (Q, far)) ; gives the new picture."""
    w, h = size; out = None
    for T, X, draw in parts:
        C = clean(im, T, X, w, h, getattr(draw, 'skip', None), getattr(draw, 'crisp', 170), getattr(draw, 'rim', .6)); M, far, Q = spread(T, X, w, h, 6.)
        if hasattr(draw, 'even'): C = np.where(M[..., None], draw.even(C, Q), C)
        if out is None: out = C.copy()
        f = draw(Q); inside = far > 0; k = (f * C.mean(-1))[inside].mean() / max(C[inside].mean(), 1e-6) if inside.any() else 1; f = np.clip(f / k, .35, 1.9); out[M] = (C * f[..., None])[M]
    return Image.fromarray(np.clip(out, 0, 255).astype('uint8'))
