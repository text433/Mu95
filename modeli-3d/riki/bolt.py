"""Lightning picture for the blade: black is see-through in the game (added light)."""
import random
from PIL import Image, ImageChops, ImageDraw, ImageFilter


def path(rnd, a, b, sway, depth=7):
    pts = [a, b]
    for _ in range(depth):
        out = []
        for p, q in zip(pts, pts[1:]):
            out += [p, ((p[0] + q[0]) / 2 + rnd.uniform(-sway, sway), (p[1] + q[1]) / 2)]
        pts, sway = out + [pts[-1]], sway * .52
    return pts


def picture(w=256, h=1024, seed=11):
    """A bolt jumping from side to side along the blade, with thin side branches."""
    rnd, k = random.Random(seed), 2
    W, H = w * k, h * k
    lines = []
    for thick in (8,):
        keys, z = [(rnd.uniform(.3, .7), 0)], 0
        while z < 1:
            x = rnd.uniform(.08, .92)
            while abs(x - keys[-1][0]) < .28:
                x = rnd.uniform(.08, .92)
            z = min(z + rnd.uniform(.03, .10), 1)
            keys.append((x, z))
        full = []
        for p, q in zip(keys, keys[1:]):
            full += path(rnd, (p[0] * W, p[1] * H), (q[0] * W, q[1] * H), W * .13, 6)
        lines.append((full, thick))
        for _ in range(7):
            p = full[rnd.randrange(len(full))]
            q = (min(max(p[0] + rnd.uniform(-.5, .5) * W, .06 * W), .94 * W), min(p[1] + rnd.uniform(-.06, .06) * H, .97 * H))
            lines.append((path(rnd, p, q, W * .08, 6), 3))
    core, thick = Image.new('L', (W, H)), Image.new('L', (W, H))
    c, t = ImageDraw.Draw(core), ImageDraw.Draw(thick)
    for p, r in lines:
        c.line(p, fill=255, width=r, joint='curve')
        t.line(p, fill=255 if r > 4 else 150, width=r * 3, joint='curve')
    glow = lambda im, r, gain: im.filter(ImageFilter.GaussianBlur(r)).point(lambda v: min(255, int(v * gain)))
    tint = lambda im, rgb: Image.merge('RGB', [im.point(lambda v, f=f: int(v * f / 255)) for f in rgb])
    out = tint(glow(thick, 22, 1.3), (0, 40, 190))
    for layer in (tint(glow(thick, 9, 1.5), (20, 130, 255)), tint(glow(core, 1.6, 1.2), (235, 248, 255))):
        out = ImageChops.lighter(out, ImageChops.add(out, layer))
    return out.resize((w, h), Image.LANCZOS)


if __name__ == '__main__':
    picture().save('bolt.png')
