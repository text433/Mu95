"""Plain copies of six MU items: same parts, sizes and colours, drawn anew.
Each function fills a Build and returns (detail unit, texture size, bake reach)."""
import math
from mathutils import Vector as V
from kit import TAU, curve


def both(b, fn):
    for s in (1, -1):
        fn(s)


def sword(b):       # Lightning Sword
    X = -.5
    at = lambda q: V((X + q[0], q[1], q[2]))
    mix = lambda p, q, t: p + (q - p) * t
    ends = (30.3, 10.5), (139.9, 4.42)      # where the bevel starts
    bevel = lambda z: mix(ends[0][1], ends[1][1], (z - 30.3) / 109.6)
    inner = lambda z: mix(4.9, 4.4, (z - 36.6) / 103.3)
    outer = lambda z: mix(11.9, 7.7, (z - 37.7) / 95.2) if z < 132.9 else mix(7.7, 3.35, (z - 132.9) / 33.4)
    for d in (1, -1):       # two prongs, open between them up to the points
        def prong(z, zb=0, zi=0, t=2.4):
            q = (outer(z), 0, z), (bevel(zb or z), -t, zb or z), (inner(zi or z), -t, zi or z), (inner(zi or z), t, zi or z), (bevel(zb or z), t, zb or z)
            return [at((d * x, y, h)) for x, y, h in q]
        b.loft([prong(37.7, 30.3, 36.6), prong(85), prong(132.9), prong(139.9), [at((d * 3.35, 0, 166.3))]], 'ivory')
        for s in (1, -1):
            if not b.hi:
                break

            def flat(u, v):
                z = mix(30.4, 139, v)
                i = max(inner(z), 4.9 + (36.6 - z) * .889)
                return at((d * mix(i, bevel(z), .04 + .92 * u), s * 2.42, z))

            def dark(u, v):         # broad steel at the guard, thin grooves further up
                g = lambda c, w: math.exp(-((u - c) / w) ** 2)
                return min(1, max(0, (1 - v) ** 1.1 * (1.0 * g(.52, .30) + .30 * g(.12, .10)) + .75 * g(.30, .07) + .60 * g(.78, .06)))
            b.patch(flat, 28, 60, 'ivory', dark)

            def slope(u, v):
                z = mix(39, 164, v)
                x0 = bevel(z) if z < 139.9 else mix(4.42, 3.35, (z - 139.9) / 26.4)
                y0 = 2.4 if z < 139.9 else 2.4 * (166.3 - z) / 26.4
                return at((d * mix(x0, outer(z), .05 + .9 * u), s * (y0 * (.95 - .9 * u) + .02), z))
            b.patch(slope, 16, 40, 'ivory', lambda u, v: .55 * math.exp(-((u - .16) / .07) ** 2) + .22 * math.exp(-((u - .75) / .12) ** 2))
    # upper guard: two points swept outwards, as one piece with the foot of the prongs
    P, F = {}, []
    for d in (1, -1):
        P.update({(d, 'tip'): (29.9 * d, 0, 18.9), (d, 'out'): (11.9 * d, 0, 37.7), (d, 'low'): (7.3 * d, 0, 25.2), (d, 'side'): (5 * d, 0, 22.3)})
        for s in (1, -1):
            P.update({(d, 'bev', s): (10.5 * d, 2.4 * s, 30.3), (d, 'in', s): (4.9 * d, 2.4 * s, 36.6), (d, 'foot', s): (2 * d, 3 * s, 22.3)})
            T, O, L, S, B, I, G = [(d, q) for q in ('tip', 'out', 'low', 'side')] + [(d, q, s) for q in ('bev', 'in', 'foot')]
            F += [(T, O, B), (T, B, L), (L, B, G), (L, G, S), (B, I, G)]
        F += [((d, 'out'), (d, 'bev', 1), (d, 'bev', -1)), ((d, 'bev', 1), (d, 'in', 1), (d, 'in', -1), (d, 'bev', -1))]
    for s in (1, -1):
        F.append(((1, 'in', s), (-1, 'in', s), (-1, 'foot', s), (1, 'foot', s)))
    F += [((1, 'in', 1), (-1, 'in', 1), (-1, 'in', -1), (1, 'in', -1)),
          ((1, 'side'), (1, 'foot', 1), (-1, 'foot', 1), (-1, 'side'), (-1, 'foot', -1), (1, 'foot', -1))]
    keys = list(P)
    b.mesh([at(P[q]) for q in keys], [[keys.index(q) for q in f] for f in F], 'pewter')
    def wing(x, lo, hi, t):
        m = (lo + hi) / 2
        return [V((x, 0, lo)), V((x, -t, m - (hi - lo) * .18)), V((x, -t, m + (hi - lo) * .22)), V((x, 0, hi)), V((x, t, m + (hi - lo) * .22)), V((x, t, m - (hi - lo) * .18))]
    # lower guard: a flat diamond
    rings = [[V((-19.5, 0, 16.7))], wing(-10, 13.6, 20.0, 2.2), wing(X, 11, 22.3, 3.7), wing(9, 13.6, 20.0, 2.2), [V((19.2, 0, 17.0))]]
    b.loft(rings, 'stone')
    b.freeze()
    if b.hi:
        for s in (1, -1):
            for d in (1, -1):
                P = lambda x, z, k=.05: b.snap(X + d * x, z, s, k)
                # ridges and scrolls on the wings
                b.line([P(*q) for q in ((9.9, 30.0), (14, 27.4), (20, 23.9), (28, 19.7))], .40, 'pewter')
                b.line([P(*q) for q in ((12.4, 36.2), (17, 31.4), (22, 26.3), (28.4, 20.0))], .30, 'pewter')
                b.line([P(*q) for q in ((8.4, 26.0), (13, 24.2), (20, 21.7), (27.5, 19.3))], .34, 'bronze')
                b.line([P(*q) for q in ((4.9, 36.0), (7.4, 33.0), (9.8, 30.2), (6.9, 26.4), (2.4, 23.0))], .34, 'bronze')
                for cx, cz, r, h in ((2.7, 33.4, 1.9, 1), (6.4, 30.4, 1.9, -1), (2.5, 28.6, 1.7, -1), (4.5, 25.9, 1.2, 1)):
                    b.line([P(cx + r * (1 - i / 15) * math.cos(h * i * .62), cz + r * (1 - i / 15) * math.sin(h * i * .62)) for i in range(14)], .30, 'pewter' if h > 0 else 'bronze')
                for cx, cz in ((12.6, 31.6), (15.8, 28.9), (19.2, 26.0)):
                    b.ball(P(cx, cz), .42, 'bronze')
                # gold teeth on the diamond
                for i in range(8):
                    x, h = 1.4 + i * 2.1, 5.2 * (1 - (1.4 + i * 2.1) / 19.4)
                    b.tube([P(x, 16.8 + h * .92, 0), P(x + .9, 16.8, .1), P(x + .2, 16.8 - h * .92, 0)], [.2, .72, .2], 'gold')
            b.line([b.snap(X + 1.0 * math.cos(a), 30.6 + 2.0 * math.sin(a), s, .05) for a in [k * TAU / 16 for k in range(17)]], .30, 'bronze')
    # grip and spike pommel
    b.turned([(19.6, 2.6), (-11.8, 2.6)][::-1], 'wire', 8, at=(X, 0))
    b.coil(-11.2, 11, 2.6, 2.4, .16, 'wire')
    b.turned([(-34.2, 0), (-30, .7), (-14.7, 2.9), (-12.6, 2.9), (-11.4, 2.5)], 'brass', 8, at=(X, 0))
    if b.hi:
        for z, r in ((-13.4, 2.9), (-15.4, 2.75), (-19, 2.2)):
            b.turned([(z - .5, r), (z, r + .35), (z + .5, r)], 'stone', at=(X, 0))
    return .8, 1024, .9


def axe(b):         # Larkan Axe
    X, Y = -.5, .4
    b.turned([(108.7, 0), (95.2, 2.4), (94.6, 2.4)][::-1], 'edge', 8, at=(X, Y))
    b.turned([(18, 2.35), (95.2, 2.35)], 'wood', 8, at=(X, Y))
    b.turned([(-31.9, 3.5), (18, 3.5)], 'leather', 8, at=(X, Y))
    if b.hi:
        for z, r, m in ((95.0, 2.5, 'steel'), (92.6, 2.5, 'gold'), (75.6, 2.5, 'gold'), (18, 3.5, 'steel'), (-31.2, 3.5, 'steel')):
            b.turned([(z - .9, r - .2), (z - .4, r + .3), (z + .4, r + .3), (z + .9, r - .2)], m, at=(X, Y))
        path = [V((X + 3.42 * math.cos(i * .3), Y + 3.42 * math.sin(i * .3), -30 + 47 * i / 420)) for i in range(420)]
        b.tube(path, [.42] * 420, 'leather', 6, sub=1, square=True)
    lerp = lambda p, q, t: p + (q - p) * t
    mid = 84.6
    def rim(v):         # line between gold and steel, v 0..1 upwards
        k = 1 - (2 * v - 1) ** 2
        return 15.4 + 5.0 * k, lerp(68.4, 101.3, v), 2.5 - .9 * k
    def fan(d, t, v, side, k=0.):
        x1, z1, y1 = rim(v)
        return V((X + d * lerp(7.0, x1, t), Y + side * (lerp(3.7, y1, t) + k), lerp(lerp(77.2, 91.7, v), z1, t)))
    vs = [0, .25, .5, .75, 1]
    for d in (1, -1):
        b.loft([[fan(d, t, v, 1) for v in vs] + [fan(d, t, v, -1) for v in reversed(vs)] for t in ((0, .5, 1) if not b.hi else [i / 12 for i in range(13)])], 'gold')
        # steel edge; the right one has the old chip in it
        st = [((17.4, 117.1), None)]
        cuts = [(101.3, 1.0, 21.45)]
        if d == 1:
            cuts += [(94.6, .8, 23.1), (93.2, .757, 18.6), (92.7, .74, 23.6)]
        cuts += [(mid, .5, 25.9), (68.4, 0, 21.45)]
        rings = [[V((X + d * 17.4, Y, 117.1))]]
        for z, v, x in cuts:
            bx, bz, by = rim(v)
            e, k = V((X + d * x, Y, z)), .55
            mx, mz = lerp(bx, x, k), lerp(bz, z, k)
            rings.append([e, V((X + d * mx, Y - by * .62, mz)), V((X + d * bx, Y - by, bz)), V((X + d * bx, Y + by, bz)), V((X + d * mx, Y + by * .62, mz))])
        rings.append([V((X + d * 17.4, Y, 52.6))])
        b.loft(rings, 'edge')
        for s in (1, -1):
            if not b.hi:
                break
            row = lambda t, a=.03, z=.97, k=0: [fan(d, t, lerp(a, z, i / 12), s, k) for i in range(13)]
            for t, r in ((.985, .55), (.90, .22), (.66, .45), (.60, .2), (.30, .42), (.05, .5)):
                b.line(row(t), r, 'gold')
            for v in (.03, .97):
                b.line([fan(d, t, v, s) for t in (0, .5, 1)], .45, 'gold')
            # brown fields between the ridges
            for t0, t1 in ((.69, .88), (.34, .57), (.09, .26)):
                g = [[fan(d, lerp(t0, t1, i / 3), lerp(.07, .93, j / 12), s, .10) for j in range(13)] for i in range(4)]
                n = len(b.v)
                b.v += [p for q in g for p in q]
                for i in range(3):
                    for j in range(12):
                        a = n + i * 13 + j
                        b.f.append((a, a + 1, a + 14, a + 13))
                        b.m.append(b.slot('lacquer'))
            # the eye, with a ray to each side
            c = lambda u, v, k=.15: fan(d, .455 + u, .5 + v, s, k)
            b.line([c(.115 * math.cos(a), .13 * math.sin(a)) for a in [k * TAU / 20 for k in range(21)]], .42, 'gold')
            b.ball(c(0, 0, .05), 1.25, 'gold', stretch=(1, .5, 1.25))
            b.ball(c(0, 0, .45), .8, 'void', stretch=(1, .5, 1.25))
            for w in (1, -1):
                b.line([c(-.09, w * .16), c(0, w * .22), c(.08, w * .33), c(.05, w * .40)], .34, 'gold')
                b.line([c(.10, w * .15), c(.09, w * .24)], .26, 'gold')
                b.line([fan(d, .10, .5 + w * .05, s, .1), fan(d, .19, .5 + w * .20, s, .1), fan(d, .24, .5 + w * .38, s, .1)], .34, 'gold')
                for i in range(5):
                    b.ball(fan(d, .785, .5 + w * (.08 + i * .085), s, .1), .38, 'gold')
            b.ball(fan(d, .17, .5, s, .1), .6, 'gold')
    # hub with a face on each side
    b.loft([[V((X + x, Y + y, z)) for x, y in ((-7, -3.7), (7, -3.7), (7, 3.7), (-7, 3.7))] for z in (77.2, 91.7)], 'gold')
    if b.hi:
        for s in (1, -1):
            F = lambda x, z, k=0: V((X + x, Y + s * (3.7 + k), mid + z))
            for z in (-6.6, 6.6):
                b.line([F(-7, z), F(7, z)], .5, 'gold')
            for x in (-6.5, 6.5, -4.9, 4.9):
                b.line([F(x, -6.6), F(x, 6.6)], .36, 'gold')
            b.loft([[V((X + 4.0 * r * math.cos(a), Y + s * (3.6 + h), mid + (5.9 if math.sin(a) > 0 else 6.2) * r * math.sin(a))) for a in [k * TAU / 28 for k in range(28)]]
                    for r, h in ((1, 0), (.95, .35), (.8, .5), (.45, .6))], 'gold')
            for w in (1, -1):
                b.ball(F(w * 1.55, 1.1, .5), .85, 'void', stretch=(1.15, .22, .6))
                b.line([F(w * .5, 1.9, .5), F(w * 1.5, 2.6, .5), F(w * 2.8, 1.9, .42)], .3, 'gold')
                b.line([F(w * 2.9, 4.2, .3), F(w * 3.6, 0, .2), F(w * 2.6, -4.2, .3)], .28, 'gold')
            b.tube([F(0, 1.8, .4), F(0, -.4, .6), F(0, -1.0, .5)], [.3, .5, .45], 'gold')
            b.line([F(-1.2, -2.6, .62), F(0, -2.4, .7), F(1.2, -2.6, .62)], .26, 'void')
            b.line([F(-1.0, -3.2, .5), F(0, -3.4, .6), F(1.0, -3.2, .5)], .3, 'gold')
    return .8, 1024, 1.1


def horn(b, sections, root, tip, bone_from):
    """Claw of the staff: sections are (outer, inner a, inner b), as measured on the original."""
    rings, mats = [[V(root)]], []
    for o, p, q in sections:
        o, p, q = V(o), V(p), V(q)
        c = (o + p + q) / 3
        out = lambda m: c + (m - c) * 1.32
        rings.append([o, out((o + p) / 2), p, q, out((o + q) / 2)])
    rings.append([V(tip)])
    cutoff = len(rings) - 1 - bone_from
    b.loft(rings[:cutoff + 1], 'horn', (False, False))
    b.loft(rings[cutoff:], 'tip', (False, False))
    if b.hi:
        for i, r in enumerate(rings[1:-1], 1):
            if i == cutoff:
                b.line(r + [r[0]], .5, 'tip')
            elif i < cutoff and len(rings[i + 1]) == 5:
                # each plate ends in a gold chevron pointing to the tip
                for k, side in ((1, 2), (4, 3)):
                    peak = r[k].lerp(rings[i + 1][k], .30)
                    b.line([r[0], peak], .46, 'bronze')
                    b.line([peak, r[side]], .46, 'bronze')
        for k in (2, 3):
            b.line([r[k] for r in rings[1:cutoff + 1]], .30, 'bronze')


def skull(x, y, z):
    """Carving of the skull: how deep and how dark at a point of its smooth body."""
    x = abs(x)
    soft = lambda d: 1 / (1 + math.exp(min(60, max(-60, d))))          # 1 inside, 0 outside
    blob = lambda cx, cz, w, h: math.exp(-((x - cx) / w) ** 2 - ((z - cz) / h) ** 2)
    band = lambda v, c, w: math.exp(-((v - c) / w) ** 2)
    temple = .72 * soft((-8.6 - y) / .7) * soft((y - 3) / 1.2) * soft((7.2 - x) * 2) * max(band(z, 76.4, 2.6), .8 * band(z, 69, 2.2))
    temple += .85 * soft((4.5 - y) / 1.2) * band(z, 70.8, 2.6) * soft((3 - x) * 1.2) + .5 * soft((61.5 - z) * -1) * soft((-6 - y))
    fade = soft((y + 5) / .7)       # the face ends at the cheeks
    u, w = x - 4.85, z - 76.6 + (x - 4.75) * .10
    eye = soft(((abs(u) / 3.25) ** 2.6 + (abs(w) / 2.95) ** 2.6 - 1) * 8)
    rim = math.exp(-(((abs(u) / 3.7) ** 2.4 + (abs(w) / 3.3) ** 2.4 - 1) * 3.2) ** 2)
    half = .35 + (74.3 - z) * .30
    nose = soft((x - half) * 6) * soft((z - 74.2) * 4) * soft((69.7 - z) * 4)
    hollow = blob(7.4, 67.4, 2.0, 2.8)
    bone = blob(6.4, 71.6, 3.0, 1.1)
    deep = 3.2 * eye + 2.0 * nose + 1.3 * hollow - .55 * rim * (1.3 if w > 0 else .7) - .7 * bone
    dark = .96 * eye + .97 * nose + .88 * hollow + .45 * blob(9.6, 80, 2.0, 4) + .28 * blob(3, 83.5, 2.4, 1.6) + .5 * blob(6.0, 62.6, 1.6, 2.0)
    dark += .30 * blob(0, 70.0, 5, .8)
    if z < 69.4:            # teeth: fangs beside the four in front, worn and dirty
        gums, best = soft((x - 5.6) * 4), 0
        for cx, r, top, foot in ((.62, .60, 69.0, 66.3), (1.85, .58, 69.0, 66.2), (3.05, .56, 69.0, 66.2), (4.35, .66, 69.2, 64.6),
                                 (.60, .52, 65.6, 62.6), (1.70, .52, 65.6, 62.6), (2.80, .50, 65.5, 62.6), (5.35, .45, 68.8, 66.0)):
            m, h = (top + foot) / 2, (top - foot) / 2
            best = max(best, 1 - (abs(x - cx) / r) ** 2.6 - (abs(z - m) / h) ** 4)
        deep += gums * soft((62.0 - z) * 3) * (.55 - 1.0 * max(0, best) ** .5)
        dark += gums * soft((62.0 - z) * 3) * (.88 * (1 - min(1, max(0, best) * 2.2)))
    return deep * fade, min(.98, max(0, dark * fade + temple))


def staff(b):       # Gorgon Staff
    X, Y = .1, .4
    b.turned([(-41.8, 2.6), (64, 2.6)], 'stone', 8, at=(X, Y))
    b.turned([(-84.5, 0), (-44.2, 5.8), (-41.6, 2.7)], 'horn', 8, at=(X, Y))
    if b.hi:
        for z, r in ((-43.4, 4.5), (-24, 2.6), (.6, 2.6), (18.7, 2.6), (40, 2.6), (58, 2.6)):
            b.turned([(z - 1.1, r - .2), (z - .5, r + .5), (z + .5, r + .5), (z + 1.1, r - .2)], 'gold', at=(X, Y))
        def on(a, z, r=2.62):
            return V((X + r * math.cos(a), Y + r * math.sin(a), z))
        for z0, z1 in ((-41, -25.5), (-22.5, -1), (20.5, 38.5), (41.5, 56.5)):
            for k in range(4):      # arches and dots
                a0 = k * TAU / 4
                h = z1 - z0
                for g, r in ((0, .30), (.18, .18)):
                    b.line([on(a0 + .70 - g, z0 + 1), on(a0 + .62 - g, z0 + h * .5), on(a0 + .28 - g * .6, z0 + h * .82), on(a0, z0 + h * (.95 - g * .5)),
                            on(a0 - .28 + g * .6, z0 + h * .82), on(a0 - .62 + g, z0 + h * .5), on(a0 - .70 + g, z0 + 1)], r, 'gold')
                b.ball(on(a0, z0 + h * .30, 2.5), .62, 'bone', stretch=(1, 1, 1.5))
                b.ball(on(a0 + TAU / 8, z0 + h * .92, 2.5), .5, 'bone')
        b.coil(1.8, 17.6, 2.6, 1.3, .5, 'leather')
        for k in range(4):          # inlay on the foot spike
            a0 = k * TAU / 4 + .4
            c = lambda a, z: V((X, Y, z)) + V((math.cos(a), math.sin(a), 0)) * (5.8 * (z + 84.5) / 40.3 + .02)
            for g, r in ((0, .34), (.22, .2)):
                b.line([c(a0 + .62 - g, -45), c(a0 + .5 - g, -54), c(a0, -66 + g * 20), c(a0 - .5 + g, -54), c(a0 - .62 + g, -45)], r, 'gold')
            b.line([c(a0 + TAU / 8, -46), c(a0 + TAU / 8, -80)], .2, 'gold')
    for d in (1, -1):
        m = lambda p: (d * p[0], p[1], p[2])
        horn(b, [[m(p) for p in s] for s in (((17.8, -4, 82.7), (-.7, 6.9, 80.6), (-2.4, 2.9, 78.9)), ((20, -7.9, 97.4), (11.2, -1.5, 93.1), (10.1, -4.3, 92)),
                                            ((18.8, -9.7, 109.4), (14.8, -5.8, 104.4), (14, -7.7, 103.6)), ((14, -10.4, 123.2), (11.8, -7.9, 119.5), (11.2, -9.2, 119)),
                                            ((7.3, -8.5, 128.3), (5.5, -7, 127.2), (5.1, -7.9, 126.9)))], m((5.3, 6.5, 58.5)), m((3.8, -9.1, 138.5)), 2)
        horn(b, [[m(p) for p in s] for s in (((9.5, 1.6, -54.7), (7.3, 1.7, -42.7), (8.9, -1.3, -42.9)), ((15.3, 4.2, -55), (12.6, 3.9, -48.9), (13.7, 1.8, -49)),
                                            ((22.2, 7.1, -51.3), (20.2, 6.8, -47.6), (20.9, 5.4, -47.7)), ((25.2, 8, -44), (24.6, 8.1, -41.4), (25.1, 7.2, -41.5)))],
             m((2.3, -2, -49.9)), m((27.9, 8.7, -31.9)), 1)
    # skull, looking to -y
    def ring(z, w, y0, y1, n=10):
        c, h = (y0 + y1) / 2, (y1 - y0) / 2
        return [V((w * math.cos(TAU * (k + .5) / n), c + h * math.sin(TAU * (k + .5) / n), z)) for k in range(n)]
    start = len(b.v)
    b.loft([ring(59.8, 4.6, -10.2, -2.0), ring(63, 6.2, -11.2, 1.5), ring(66.3, 7.4, -11.3, 5.5), ring(70.3, 9.0, -11.5, 10.6), ring(74, 10.0, -11.7, 12.6), ring(78.4, 11.0, -12.3, 13.4),
            ring(82.6, 9.8, -11.0, 12.2), ring(85.6, 7.4, -8.6, 9.4), [V((-.2, .4, 87.6))]], 'bone', smooth=(1, 26, 26))
    if b.hi:
        for i in range(start, len(b.v)):
            deep, b.dark[i] = skull(*b.v[i])
            b.v[i].y += deep
    return .9, 1024, 1.7


OUTLINE = [(0, 65.6), (12.8, 62.6), (23.2, 52.2), (27.6, 37.4), (5.4, -42), (0, -44.5), (-5.4, -42), (-27.6, 37.4), (-23.2, 52.2), (-12.8, 62.6)]


def shield(b):      # Dragon Slayer Shield
    pts = []
    for i, (x, z) in enumerate(OUTLINE):       # the arch gets a point between each pair, the long sides stay straight
        pts.append((x, z))
        if i not in (3, 4, 5, 6):
            p = [V((*OUTLINE[(i + j) % 10], 0)) for j in (-1, 0, 1, 2)]
            for a, c in ((0, 1), (3, 2)):       # the long side must not bend the arch
                if p[a].y < 0:
                    p[a] = V((p[c].x, p[c].y - 14, 0))
            pts.append(tuple(curve(p, 1.5))[:2])
        elif i in (3, 6):
            n = OUTLINE[i + 1]
            pts += [tuple(x0 + (x1 - x0) * k for x0, x1 in zip((x, z), n)) for k in (.33, .66)]
    c = V((0, 33.8, 0))
    def ring(k, y):
        return [V((x * k, y, c.y + (z - c.y) * k)) for x, z in pts]
    face = lambda x, z, k=0.: V((x, 16.4 - 8.0 * depth(x, z) + k, z))
    def depth(x, z):        # 0 in the middle, 1 at the rim
        best = 0
        for (x0, z0), (x1, z1) in zip(pts, pts[1:] + pts[:1]):
            z0, z1 = z0 - c.y, z1 - c.y
            den = x0 * z1 - x1 * z0
            if den:
                best = max(best, ((z1 - z0) * x - (x1 - x0) * (z - c.y)) / den)
        return min(best, 1)
    b.loft([ring(1, 6.9), ring(1.0, 8.8), ring(.955, 9.4), ring(.93, 8.9)], 'steel' if b.hi else 'enamel', (False, False))
    b.weld = True
    b.loft([ring(.93, 8.9), ring(.5, 12.4), [V((0, 16.4, c.y))]], 'enamel', (False, False))
    b.loft([[V((0, 12.6, c.y))], ring(.5, 9.6), ring(1, 6.9)], 'leather', (False, False))
    if b.hi:
        for i, p in enumerate(ring(.975, 9.2)):
            b.ball(p, .62, 'gold', stretch=(1, .7, 1))
        b.line(ring(.925, 9.15) + ring(.925, 9.15)[:1], .40, 'gold')
        b.line(ring(1.0, 8.3) + ring(1.0, 8.3)[:1], .45, 'copper')
        # the dragon, rearing, head towards +x
        G = lambda *q: [face(-x, z, k) for x, z, k in q]
        t = lambda path, r, flat=.30: b.tube(G(*[(x, z, k * .6) for x, z, k in path]), r, 'gild', side=(0, 1, 0), flat=flat, sub=6)
        t(((-9, 44, .5), (-6.5, 49, .4), (.8, 51.2, .4), (7.2, 45.8, .4), (4.8, 37.8, .5), (-.6, 30, .6), (.8, 22.4, .7), (5.2, 14, .6), (9.6, 6.6, .5), (8.6, 2, .4)),
          [1.5, 1.7, 1.9, 2.3, 3.0, 3.8, 3.7, 3.0, 3.3, 2.2])
        t(((9.8, 8, .5), (6.6, .5, .6), (7.6, -5.5, .5), (4.6, -10.6, .5), (-1.5, -14.2, .4)), [3.5, 2.7, 1.6, 1.4, .9])
        t(((8.4, 9, .4), (2.4, 5.2, .5), (3.8, -1.5, .4), (-.6, -5.4, .4)), [2.6, 1.8, 1.2, .8])
        t(((-1.6, 29.5, .5), (-7.6, 23.4, .7), (-12.6, 19.2, .6), (-18.2, 23.0, .5)), [2.5, 1.9, 1.4, .9])
        t(((-.6, 27, .5), (-5.6, 20.4, .6), (-9.4, 14.6, .5), (-13.8, 14.4, .4)), [2.1, 1.6, 1.2, .8])
        t(((9.8, 6, .4), (5, 1.2, .3), (-3.4, -1.2, .4), (-10.2, 2.4, .4), (-12, 8.4, .4), (-8.8, 11.6, .4)), [1.6, 1.3, 1.1, .9, .7, .2])
        for x, z, dx, dz in ((-18.2, 23.0, -2.6, .8), (-18.2, 23.0, -1.6, 2.6), (-18.2, 23, -2.4, -1.4), (-13.8, 14.4, -2.4, .8), (-13.8, 14.4, -2.0, -1.4),
                             (-1.5, -14.2, -3.2, .2), (-1.5, -14.2, -2.6, -2.2), (-1.5, -14.2, -1.8, 1.6), (-.6, -5.4, -2.4, -.4), (-.6, -5.4, -1.8, -2)):
            t(((x, z, .4), (x + dx, z + dz, .3)), [.62, .05])
        # head
        t(((-7.4, 47, .7), (-10, 43.6, .9), (-13.4, 40.6, .6)), [2.3, 1.9, .9])
        t(((-8, 43.6, .5), (-10.2, 40.2, .5), (-12.4, 37.8, .3)), [1.3, .9, .4])
        t(((-13.0, 41.6, .7), (-14.4, 42.2, .6)), [.6, .05])
        for q in ((-7.6, 48.4, -9.4, 53.6), (-6, 49.2, -5.6, 54.6), (-3.4, 51.6, -1.8, 55.8), (1.4, 52, 4.2, 55.4), (5.6, 49, 9.2, 50.8), (7.8, 44.6, 11.4, 44.4)):
            t(((q[0], q[1], .3), (q[2], q[3], .2)), [.9, .05])
        b.ball(face(9.6, 44.6, 1.05), .55, 'void', stretch=(1, .6, 1))
        # wing of five feathers
        for x, z, w in ((16.6, 53, 1.5), (20.6, 43.5, 1.5), (21.4, 34.5, 1.5), (20.4, 25.6, 1.4), (15.8, 17.6, 1.3)):
            t(((2.6, 31.5, .5), (9.6 + (x - 16) * .3, 33 + (z - 33) * .42, .6), (x, z, .3)), [1.5, w, .1])
        t(((1.6, 33, .6), (7.4, 34.6, .7), (12.4, 41, .5), (16.6, 53, .4)), [1.9, 1.5, 1.1, .1])
        for i in range(5):      # belly plates
            p, q = (-3.2 + i * 1.5, 27.6 - i * 3.6), (.6 + i * 1.45, 28.6 - i * 3.6)
            b.line(G((*p, 1.15), (*[(a + z) / 2 for a, z in zip(p, q)], 1.55), (*q, 1.25)), .18, 'bronze')
        # two buckled straps at the back
        back = lambda x, z, k=0.: V((-x, 12.6 - 5.7 * depth(x, z) - k, z))
        for z in (4.7, 18.4):
            b.loft([[back(x, z + dz, k) for dz, k in ((-2.3, .1), (-2.0, .8), (2.0, .8), (2.3, .1))] for x in [i for i in range(0, 15)]], 'enamel')
            b.line([back(x, z + dz, 1.1) for x, dz in ((-5, 3.6), (-5, -3.6), (5, -3.6), (5, 3.6), (1.6, 3.6))], .62, 'cork')
            b.line([back(-5, z, 1.2), back(1.5, z, 1.3)], .42, 'cork')
            b.ball(back(13, z, .8), .8, 'copper')
        b.ball(back(9.4, 31, .1), 1.0, 'copper')
        b.line([p + V((0, -.2, 0)) for p in ring(.96, 7.1) + ring(.96, 7.1)[:1]], .5, 'copper')
    return .8, 1024, 3.2


def potion(b):      # Large Healing Potion: six-sided bottle
    six = dict(n=6, twist=-TAU / 12, facets=True, at=(.05, .2))
    b.turned([(.1, 9.65), (23.3, 9.65)], 'ruby', **six)
    b.turned([(23.3, 9.65), (33.2, 4.55)], 'glass', **six)
    b.turned([(33.2, 4.55), (37.4, 4.55)], 'cork', **six)
    for z0, z1 in ((3.5, 7.2), (17.2, 19.5)):
        b.turned([(z0, 9.6), (z0, 10.7), (z1, 10.7), (z1, 9.6)], 'copper', **six)
        if b.hi:
            for z in (z0 + .35, z1 - .35):
                b.turned([(z - .25, 10.6), (z, 10.9), (z + .25, 10.6)], 'copper', **six)
    if b.hi:
        b.turned([(32.7, 4.75), (33.0, 4.9), (33.6, 4.9), (33.9, 4.6)], 'copper', **six)
    return .3, 512, .9


def jewel(b):       # Jewel of Bless: six-sided double pyramid
    six = [V((10.05 * math.cos(k * TAU / 6), 10.05 * math.sin(k * TAU / 6), 16.8)) for k in range(6)]
    b.loft([[V((0, 0, .2))], six, [V((0, 0, 25.1))]], 'bless')
    return .35, 512, .2


ALL = {'Sword15': sword, 'Axe08': axe, 'Staff05': staff, 'Shield06': shield, 'Potion04': potion, 'Jewel01': jewel}
