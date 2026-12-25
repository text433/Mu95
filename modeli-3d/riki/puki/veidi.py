"""veidi.py: what the dragon sets look like. x to the figure's left, -y ahead, z up; about 200 high."""
from komplekti import *

HEAD, SPINE1, SPINE, PELVIS = 20, 18, 17, 2
THIGH, CALF, FOOT, TOE = (3, 10), (4, 11), (5, 12), (6, 13)             # left, right
ARM, FOREARM, HAND = (35, 26), (36, 27), (37, 28)


def pair(shape, bones):
    return [(shape, bones[0]), (shape.mirrored(), bones[1])]


def tube(line, radii, n=8, patch=FIELD):
    """A closed sleeve along a line."""
    s, rows, spots = Shape(), [], []
    for (x, y, z), r in zip(line, radii):
        a = np.arange(n) * 2 * np.pi / n
        rows.append([[x + r * np.sin(k), y - r * np.cos(k), z] for k in a])
        spots.append([box(patch, abs((k / np.pi) % 2 - 1), len(spots) / (len(line) - 1)) for k in a])
    s.skin(rows, spots)
    return outward(s)


def fin(at, length, wide, back=0., up=0., out=0., bend=2., tip=METAL):
    """A blade from `at` going back along +y, raised by `up` and led out by `out` degrees."""
    return spike(length, wide, wide * .32, bend, 5, LACQUER, tip, .5, .8).moved(turn('z', -out) @ turn('x', up), at)


def spine(s, zs, long, up=-25, out=0.):
    """Blades down the back, standing on the body."""
    r = Shape()
    for z, l in zip(zs, long):
        p = s.surface((0.3, 60, z), (0, -1, 0))
        y = p[1] if p is not None else 10
        r.add(spike(l, l * .42, l * .13, l * .12, 5, LACQUER, METAL, .55).moved(turn('x', up), (0, y + out, z)))
    return r


def toes(length=9., wide=2.0):
    r = Shape()
    for x, a in ((5.6, -7), (10, 0), (14.4, 7)):                             # they reach ahead and down to the ground
        r.add(spike(length, wide, wide * .9, -1.5, 4, METAL, BONE, .55).moved(turn('z', 180 + a) @ turn('x', 0), (x, -20 + abs(x - 10) * .6, 4.2)))
    return r


def worn(plate, angle, middle, r, tilt=0.):
    """A plate around a limb: `angle` 0 looks ahead, 90 to the left; r = how far its root is from the middle line."""
    m = turn('z', angle)
    return plate.moved(m @ turn('x', -tilt), np.array(middle, float) + m @ [0, -r, 0])


def shoulder(at, sizes, angle=90., lift=0.):
    """Large plates one over the other: (wide, long, start, end degrees, out, up)."""
    s = Shape()
    for wide, long, start, end, out, up in sizes:
        s.add(worn(shell(wide, long, start, end, 62), angle, np.array(at, float) + [0, 0, up + lift], out))
    return s


def knight(content, drawings, out, look):
    s = Set(content, '16-BlackDragon', drawings, out, 'puki', gold, look)

    # helm: the dragon looks out over the face
    head, eyes = dragon(1., None, 3, 1.3)
    at, place = dict(m=turn('x', -6), size=.0365), (0, -34.5, 199.5)
    s.piece('Helm', [(head.moved(at=place, **at), HEAD)], [(eyes.moved(at=place, **at), HEAD)],
            lambda p, b, f: 'head' in f and (p[:, 2].max() > 193 or abs(p[:, 0]).max() > 11.8 and p[:, 1].max() > 6))

    # armor: three large plates on each shoulder, over them a horn that sweeps up and back
    def body(s):
        r = pair(shoulder((18, 0, 160), ((25, 20, 36, 6, 11, -3), (31, 24, 62, 16, 5, 5), (36, 31, 100, 34, -5, 10))), ARM)
        r += pair(Shape().add(horn(36, 1.5, 62, 38, (25, 4, 170))).add(horn(26, 1.4, 40, 52, (30, 4, 166))), ARM)
        r.append((spine(s, (154, 142, 130), (17, 15, 12)), lambda p: SPINE1 if p[2] > 133 else SPINE))
        breast = shell(23, 27, 66, -34, 40, ridge=.15).moved(turn('z', 17), (7.8, -10.4, 164.5))
        r += pair(breast, (SPINE1, SPINE1))
        r += [(shell(15, 21, 2, -20, 50).moved(at=(0, -20, 142)), SPINE)]
        r += [(shell(37, 41, 34, -14, 38).moved(turn('z', 180), (0, 13.6, 167)), lambda p: SPINE1 if p[2] > 133 else SPINE)]
        return r
    s.piece('Armor', body, (), lambda p, b, f: b in ARM + FOREARM and beyond(p, s.bones, b) > 10.5 or 'upper' in f and p[:, 1].max() > 19)

    # pants: a large plate before and behind each thigh, one at the hip
    def hips(s):
        r = pair(worn(shell(17, 29, 26, 6, 48), 34, (0, 1, 119), 13.5), THIGH)
        r += pair(worn(shell(17, 25, 26, 8, 48), 146, (0, 1, 119), 13), (PELVIS, PELVIS))
        r += pair(worn(shell(17, 22, 40, 14, 52), 90, (0, 1, 122), 15), (PELVIS, PELVIS))
        knee = shell(13.5, 17, 10, 24, 60).moved(turn('y', 180), (10, -10.5, 55))          # points up over the knee
        return r + pair(knee, CALF)
    s.piece('Pant', hips, (), lambda p, b, f: b in THIGH + CALF and beyond(p, s.bones, b) > 13)

    # gloves: a guard along the forearm with two fins, claws on the knuckles
    def hands(s):
        arm = worn(shell(15, 31, 22, 4, 62, patch=SPLINT), 80, (26.5, 0, 122), 7)
        fins = Shape()
        for z, l in ((117, 21), (108, 15)):
            fins.add(fin((28.5 + (120 - z) * .19, 4, z), l, l * .24, up=38, out=16, bend=l * .15))
        claws = Shape()
        for y in (-4.4, -1.4, 1.6):
            claws.add(spike(8, 1.5, 1.2, -1.5, 4, METAL, BONE, .5).moved(turn('z', 90) @ turn('x', 90), (36.5, y, 87)))
        return pair(arm, FOREARM) + pair(fins, FOREARM) + pair(claws, HAND)
    s.piece('Glove', hands, (), lambda p, b, f: b in FOREARM and beyond(p, s.bones, b) > 8.5)

    # boots: one guard down the shin, a spur behind, claws ahead
    def feet(s):
        shin = shell(14, 36, 2, -8, 62, patch=SPLINT).moved(at=(10, -11.5, 51))
        shin.add(tube([(10, -3, 53), (10, -2, 38), (10, -.5, 20)], (7.2, 7.4, 5.6)))
        shin.add(fin((10, 6, 26), 17, 4.4, up=42, bend=3)).add(fin((10, 6, 40), 12, 3.4, up=48, bend=2))
        return pair(toes(), TOE) + pair(shin, CALF)
    s.piece('Boot', feet, (), lambda p, b, f: b in CALF and beyond(p, s.bones, b) > 11 or b in FOOT + TOE and p[:, 1].max() > 14)
    return s


def horn(length, wide, up, out, at, bend=5.):
    """One of the long horns of the drawing, from `at` going back."""
    b = blade([(830, 128), (950, 146), (1050, 146), (1150, 110), (1250, 92), (1350, 92), (1458, 120)], [(800, 230), (900, 246), (1000, 256), (1150, 236), (1240, 224), (1330, 170), (1458, 122)], 52, 6)
    k = length / 640
    return b.moved(at=(0, -815, 180)).moved(np.diag([k * wide, k, k * wide])).moved(turn('z', -out) @ turn('x', up), at)


def wizard(content, drawings, out, look):
    s = Set(content, '18-GrandSoul', drawings, out, 'burvis', gold_on_red, look)

    # hood: a slender dragon, no jaw
    head, eyes = dragon(1., None, 3, 1.25)
    at, place = dict(m=turn('x', 4), size=.030), (0, -28, 196)
    s.piece('Helm', [(head.moved(at=place, **at), HEAD)], [(eyes.moved(at=place, **at), HEAD)], lambda p, b, f: 'head' in f and p[:, 2].max() > 190)

    # robe: two plates on each shoulder, over them three horns; a plate on the breast
    def body(s):
        r = pair(shoulder((17, 0, 160), ((26, 22, 58, 14, 6, 2), (31, 27, 100, 38, -3, 9))), ARM)
        r += pair(Shape().add(horn(40, 1.3, 64, 30, (25, 3, 169))).add(horn(29, 1.2, 44, 46, (30, 3, 166))).add(horn(20, 1.1, 24, 60, (33, 3, 161))), ARM)
        r += [(shell(22, 30, 34, -18, 46, ridge=.2).moved(at=(0, -11, 161)), SPINE1)]
        r.append((spine(s, (154, 143, 132), (12, 12, 10)), lambda p: SPINE1 if p[2] > 133 else SPINE))
        return r
    s.piece('Armor', body)

    def hips(s):
        return pair(worn(shell(15, 26, 24, 8, 48), 90, (0, 1, 122), 14.5), (PELVIS, PELVIS))
    s.piece('Pant', hips)

    def hands(s):
        arm = worn(shell(14, 30, 24, 4, 60, patch=SPLINT), 80, (26.5, 0, 122), 7)
        for z, l in ((117, 24), (108, 17)):
            arm.add(fin((28.5 + (120 - z) * .19, 4, z), l, l * .2, up=44, out=22, bend=l * .15))
        return pair(arm, FOREARM)
    s.piece('Glove', hands, (), lambda p, b, f: 'gloves' in f and b in FOREARM and beyond(p, s.bones, b) > 11)

    def feet(s):
        shin = shell(13, 34, 2, -8, 60, patch=SPLINT).moved(at=(10, -11, 50))
        shin.add(fin((10, 6, 24), 14, 3.6, up=44, bend=2)).add(fin((10, 6, 37), 11, 3., up=50, bend=1.5))
        return pair(toes(7, 1.7), TOE) + pair(shin, CALF)
    s.piece('Boot', feet)
    return s


def elf(content, drawings, out, look):
    s = Set(content, '19-Divine', drawings, out, 'elfa', gold_on_pink, look)

    # a small dragon as a circlet, long horns on each side
    head, eyes = dragon(.6, None, 2, 1.5)
    at, place = dict(m=turn('x', 14), size=.0165), (0, -21, 191.5)

    def crown(s):
        r = Shape().add(head.moved(at=place, **at))
        side = Shape().add(horn(24, 1.0, 34, 16, (8.6, -5, 186))).add(horn(19, 1.0, 14, 24, (9.4, -4, 181))).add(horn(13, 1., -6, 30, (9.4, -3, 176)))
        return [(r.add(side.both()), HEAD)]
    s.piece('Helm', crown, [(eyes.moved(at=place, **at), HEAD)], lambda p, b, f: 'test_r' in f)

    def body(s):
        r = pair(shoulder((15.5, 0, 159), ((19, 17, 40, 8, 8, -2), (23, 20, 72, 20, 2, 4), (25, 22, 104, 42, -4, 9))), ARM)
        r += pair(horn(27, 1.2, 52, 34, (23, 2, 167)), ARM)
        r.append((spine(s, (152, 142, 132), (9, 9, 8)), lambda p: SPINE1 if p[2] > 133 else SPINE))
        return r
    s.piece('Armor', body, (), lambda p, b, f: b in ARM and beyond(p, s.bones, b) > 9.5)

    def hips(s):
        r = pair(worn(shell(13, 22, 30, 6, 48), 40, (0, 1, 120), 12), THIGH)
        return r + pair(worn(shell(13, 21, 34, 10, 48), 100, (0, 1, 121), 13), (PELVIS, PELVIS)) + pair(worn(shell(13, 19, 34, 12, 48), 152, (0, 1, 120), 11.5), (PELVIS, PELVIS))
    s.piece('Pant', hips, (), lambda p, b, f: 'test2_r' in f.lower())     # the glowing veil cuts through the legs

    def hands(s):
        arm = worn(shell(12, 28, 20, 4, 60, patch=SPLINT), 80, (26.5, 0, 121), 5.5)
        for z, l in ((116, 18), (109, 13)):
            arm.add(fin((28.5 + (120 - z) * .19, 3, z), l, l * .2, up=44, out=20, bend=l * .15))
        return pair(arm, FOREARM)
    s.piece('Glove', hands, (), lambda p, b, f: 'test_r' in f)

    def feet(s):
        shin = shell(12, 34, 2, -8, 60, patch=SPLINT).moved(at=(10, -9.5, 50))
        shin.add(shell(11, 13, 10, 24, 58).moved(turn('y', 180), (10, -9, 53)))
        shin.add(fin((10, 5, 28), 12, 3., up=46, bend=2)).add(fin((10, 5, 39), 9, 2.6, up=52, bend=1.5))
        return pair(toes(6, 1.4), TOE) + pair(shin, CALF)
    s.piece('Boot', feet, (), lambda p, b, f: 'test_r' in f)
    return s
