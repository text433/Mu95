"""Bird texture with single feathers: python3 putns.py <Content> <modeli-3d/teksturas>

The wings of the original are blurs of 16x32 dots.  The layout on the model stays
(wing from below, wing from above, tail, body), every feather is drawn by itself,
and each part keeps the mean colour it had."""
import io, math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
W, H, S = 256, 512, 4                      # size of the texture, drawn S times larger


def read(path):
    with open(path, 'rb') as f:
        return Image.open(io.BytesIO(f.read()[4:])).convert('RGBA')


def feather(im, x, y, angle, length, width, colour, rng, pale=0.):
    """one feather from its root: vane with barbs, a light shaft, a dark rim"""
    c, s = math.cos(angle), math.sin(angle)
    n = 24
    half = [width * (0.35 + 0.65 * min(1, t / .25)) * math.sqrt(max(0, 1 - max(0, (t - .72) / .28) ** 2)) for t in (i / n for i in range(n + 1))]
    bend = lambda t: .06 * length * t * t
    at = lambda t, w: (x + c * t * length - s * (w + bend(t)), y + s * t * length + c * (w + bend(t)))
    d = ImageDraw.Draw(im)
    rim = [at(i / n, half[i]) for i in range(n + 1)] + [at(i / n, -half[i] * .6) for i in range(n, -1, -1)]
    shade = lambda k: tuple(int(max(0, min(255, v * k))) for v in colour) + (255,)
    d.polygon(rim, fill=shade(.45))
    vane = [at(i / n * .985, half[i] * .86) for i in range(n + 1)] + [at(i / n * .985, -half[i] * .5) for i in range(n, -1, -1)]
    d.polygon(vane, fill=shade(1.))
    for i in range(3, 40):                 # barbs run to the tip
        t = i / 40
        k = rng.uniform(.78, 1.3)
        h = half[min(n, int(t * n))]
        d.line([at(t, 0), at(min(1, t + .07), h * .84)], fill=shade(k), width=S // 2)
        d.line([at(t, 0), at(min(1, t + .05), -h * .48)], fill=shade(k * 1.12), width=S // 2)
    d.line([at(0, 0), at(.5, 0), at(.95, 0)], fill=shade(1.7 + pale), width=max(1, S * 3 // 4))


def wing(im, ox, colour, covert, rng):
    """leading edge: shoulder, wrist, tip (from the model's own layout)"""
    u = lambda a, b: ((ox + a) * W * S, b * H * S)
    shoulder, elbow, wrist, tip = u(.035, .385), u(.085, .285), u(.098, .235), u(.135, .03)
    mix = lambda p, q, t: (p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)
    unit = W * S
    # secondaries, from the body outwards, then the ten long feathers of the hand
    for i in range(10):
        t = i / 9
        p = mix(shoulder, wrist, t)
        feather(im, *p, math.radians(44 - 48 * t), unit * (.37 + .02 * t) * min(1, .68 + t), unit * .045, colour, rng)
    for i in range(10):
        t = i / 9
        p = mix(wrist, tip, t * .55)
        feather(im, *p, math.radians(-8 - 74 * t ** .9), unit * (.39 - .15 * t * t), unit * (.043 - .011 * t), colour, rng)
    # two rows of short feathers hide the roots
    for row, (l, w) in enumerate(((.2, .03), (.115, .026))):
        for i in range(15):
            t = i / 14
            p = mix(shoulder, wrist, t / .6) if t < .6 else mix(wrist, tip, (t - .6) / .4 * .5)
            feather(im, *p, math.radians(36 - 112 * t), unit * l * (1 - .25 * t), unit * w, [v * (.86 + .2 * row) for v in covert], rng, .2)
    d = ImageDraw.Draw(im)
    d.line([shoulder, elbow, wrist, mix(wrist, tip, .6)], fill=tuple(int(v * .8) for v in covert) + (255,), width=S * 5, joint='curve')


def tail(im, colour, rng):
    u = lambda a, b: (a * W * S, b * H * S)
    for a in (-24, 24, -17, 17, -10, 10, -4, 4, 0):
        feather(im, *u(.05, .607), math.radians(a), W * S * .27, W * S * .04, colour, rng)


def same_mean(part, old):
    """the mean colour of what shows stays as it was"""
    a, b = np.asarray(part).astype(float), np.asarray(old).astype(float)
    m = lambda p: (p[..., :3] * p[..., 3:]).sum((0, 1)) / max(1, p[..., 3].sum())
    a[..., :3] = np.clip(a[..., :3] * (m(b) + 2) / (m(a) + 2), 0, 255)
    return Image.fromarray(a.astype(np.uint8))


def make(content):
    rng = np.random.default_rng(5)
    for name in ('map/00-Lorencia/objects/bird.ozt',):
        sharp = os.path.join(content, name.replace('bird.', 'bird-hd.'))
        old = read(sharp).resize((W, H), Image.LANCZOS)
        big = Image.new('RGBA', (W * S, H * S))
        wing(big, .0, (150, 150, 146), (178, 178, 172), rng)
        wing(big, .515, (34, 36, 44), (46, 50, 62), rng)
        tail(big, (30, 33, 42), rng)
        new = big.resize((W, H), Image.LANCZOS)
        res = old.copy()
        res.paste((0, 0, 0, 0), (0, 0, W, int(H * .486)))
        for box in ((0, 0, int(W * .5), int(H * .478)), (int(W * .5), 0, W, int(H * .478)), (0, int(H * .482), int(W * .4), int(H * .728))):
            res.paste(same_mean(new.crop(box), old.crop(box)), box[:2])
        yield name, old, res


if __name__ == '__main__':
    for name, old, res in make(sys.argv[1]):
        res.save(os.path.join(sys.argv[2], name + '.webp'), lossless=True, exact=True)
        b = Image.new('RGBA', (W * 2, H), (150, 110, 150, 255))       # old and new side by side, to look at
        b.paste(old, (0, 0), old); b.paste(res, (W, 0), res)
        b.convert('RGB').save('/tmp/putns.png')
