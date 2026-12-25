"""veidi.py: what the dragon sets look like. x to the figure's left, -y ahead, z up; about 200 high."""
from komplekti import *

HEAD, SPINE1, SPINE, PELVIS = 20, 18, 17, 2
THIGH, CALF, FOOT, TOE = (3, 10), (4, 11), (5, 12), (6, 13)             # left, right
ARM, FOREARM, HAND = (35, 26), (36, 27), (37, 28)


def pair(shape, bones):
    return [(shape, bones[0]), (shape.mirrored(), bones[1])]


def plates(middle, r, angles, wide, long, tilt=15., curve=2., deep=None, tip=1.):
    """Pointed plates hanging around a vertical line, their tips led out by `tilt` degrees; angle 0 looks ahead, 90 to the left."""
    s = Shape()
    for a in angles:
        p = scale(wide, long, curve=curve, bend=-tip)
        c, d = np.sin(np.radians(a)), -np.cos(np.radians(a))
        s.add(p.moved(turn('z', a) @ turn('x', -tilt), (middle[0] + c * r, middle[1] + d * (deep or r), middle[2])))
    return s


def tube(line, radii, n=8, patch=FIELD):
    """A closed sleeve along a line."""
    s, rows, spots = Shape(), [], []
    for (x, y, z), r in zip(line, radii):
        a = np.arange(n) * 2 * np.pi / n
        rows.append([[x + r * np.sin(k), y - r * np.cos(k), z] for k in a])
        spots.append([box(patch, abs((k / np.pi) % 2 - 1), len(spots) / (len(line) - 1)) for k in a])
    s.skin(rows, spots)
    return outward(s)


def front(s, x, z, other=-9.):
    """How far ahead the body reaches there."""
    p = s.surface((x, -60, z), (0, 1, 0))
    return p[1] if p is not None and p[1] < 4 else other


def fin(at, length, wide, back=0., up=0., out=0., bend=2., tip=BRONZE):
    """A blade from `at` going back along +y, raised by `up` and led out by `out` degrees."""
    return spike(length, wide, wide * .32, bend, 5, STEEL, tip, .5, .8).moved(turn('z', -out) @ turn('x', up), at)


def spine(s, zs, long, up=-25):
    """Blades down the back, standing on the body."""
    r = Shape()
    for z, l in zip(zs, long):
        p = s.surface((0.3, 60, z), (0, -1, 0))
        y = p[1] if p is not None else 10
        r.add(spike(l, l * .42, l * .13, l * .12, 5, STEEL, BRONZE, .55).moved(turn('x', up), (0, y - 1.5, z)))
    return r


def toes(length=9., wide=2.0):
    r = Shape()
    for x, a in ((5.6, -7), (10, 0), (14.4, 7)):                             # they reach ahead and down to the ground
        r.add(spike(length, wide, wide * .9, -1.5, 4, BRONZE, BONE, .55).moved(turn('z', 180 + a) @ turn('x', 0), (x, -20 + abs(x - 10) * .6, 4.2)))
    return r


def shank(wide=11., top=52., rows=3):
    """The lower leg: a sleeve with plates down the shin."""
    r = tube([(10, -4, top), (10, -2.5, 38), (10, -1, 22)], (7, 7.2, 5.4))
    for k in range(rows):
        z = top - 2 - k * 9
        r.add(scale(wide - k, 12.5, 2.2, 3).moved(turn('x', -13), (10, np.interp(z, [22, 38, 52], [-6.6, -9.9, -11.2]), z)))
    return r


def knight(content, drawings, out):
    s = Set(content, '16-BlackDragon', drawings, out, 'puki', gold)

    # helm: the dragon looks out over the face
    head, eyes = dragon(1., None, 3, 1.3)
    at, place = dict(m=turn('x', -6), size=.0365), (0, -34.5, 199.5)
    s.piece('Helm', [(head.moved(at=place, **at), HEAD)], [(eyes.moved(at=place, **at), HEAD)],
            lambda p, b, f: 'head' in f and (p[:, 2].max() > 193 or abs(p[:, 0]).max() > 11.8 and p[:, 1].max() > 6))

    # armor: a small dragon on each shoulder over rows of plates
    small, look = dragon(.6, 14., 3, 1.45)
    at, place = dict(m=turn('z', 24) @ turn('x', -4), size=.0235), (33.5, -19, 175)
    small, look = small.moved(at=place, **at), look.moved(at=place, **at)

    def body(s):
        r = pair(small, ARM)
        r += pair(plates((23, 0, 166), 3, (10, 60, 110, 160), 12, 13, 60, 3), ARM)
        r += pair(plates((23, 0, 161.5), 8, (0, 40, 80, 120, 170), 12, 12, 36, 2.5), ARM)
        r += pair(plates((24, 0, 153), 8.6, (20, 60, 100, 145), 11.5, 12, 22, 2.5), ARM)
        r.append((spine(s, (155, 146, 137, 128, 120), (12, 14, 13, 11, 9)), lambda p: SPINE1 if p[2] > 133 else SPINE))
        return r
    s.piece('Armor', body, pair(look, ARM), lambda p, b, f: b in ARM + FOREARM and beyond(p, s.bones, b) > 10.5 or 'upper' in f and p[:, 1].max() > 17)

    # pants: plates hang around the hips, the front ones go with the legs
    def hips(s):
        r = pair(plates((0, 1, 116), 15.5, (36, 74), 14, 18, 16, 2, 12), THIGH)
        r += [(plates((0, 1, 116), 15.5, (112, 150, -112, -150), 14, 17, 16, 2, 12), PELVIS)]
        r += pair(plates((0, 1, 122), 14.6, (20, 56, 92, 128, 164), 11, 10, 24, 2, 11.4), (PELVIS, PELVIS))
        knee = tube([(10, -2, 68), (10, -4, 60), (10, -3, 50)], (8.2, 8, 7.4))
        knee.add(scale(13, 15, 3, 3.5).moved(turn('x', 186), (10, -12, 58)))             # points up over the knee
        knee.add(scale(9, 10, 2.4, 2.5).moved(turn('x', 172), (10, -14, 57)))
        knee.add(scale(12, 11, 3, 3.5).moved(turn('x', -10), (10, -12, 60)))
        return r + pair(knee, CALF)
    s.piece('Pant', hips, (), lambda p, b, f: b in THIGH + CALF and beyond(p, s.bones, b) > 13)

    # gloves: three fins along the forearm, a cuff of scales, claws on the knuckles
    def hands(s):
        arm = Shape()
        for z, l in ((117, 17), (109, 14), (101.5, 11)):
            arm.add(fin((28.5 + (120 - z) * .19, 4, z), l, l * .24, up=38, out=16, bend=l * .15))
        r = pair(plates((27.6, 0, 120), 8.2, (0, 60, 120, 180, -120, -60), 9.5, 10, 20, 2), FOREARM) + pair(arm, FOREARM)
        claws = Shape()
        for y in (-4.4, -1.4, 1.6):
            claws.add(spike(9, 1.5, 1.2, -1.5, 4, BRONZE, BONE, .5).moved(turn('z', 90) @ turn('x', 90), (36.5, y, 87)))
        return r + pair(claws, HAND)
    s.piece('Glove', hands, (), lambda p, b, f: b in FOREARM and beyond(p, s.bones, b) > 8.5)

    # boots: claws ahead, a spur behind, plates on the shin
    def feet(s):
        r = pair(toes(), TOE)
        shin = Shape().add(fin((10, 6, 20), 15, 4, up=40, bend=3)).add(fin((10, 6, 32), 12, 3.4, up=46, bend=2)).add(fin((10, 6, 43), 9, 3, up=50, bend=1.5))
        shin.add(shank())
        return r + pair(shin, CALF)
    s.piece('Boot', feet, (), lambda p, b, f: b in CALF and beyond(p, s.bones, b) > 11 or b in FOOT + TOE and p[:, 1].max() > 14)
    return s


def horn(length, wide, up, out, at, bend=5.):
    """One of the long horns of the drawing, from `at` going back."""
    b = blade([(830, 128), (950, 146), (1050, 146), (1150, 110), (1250, 92), (1350, 92), (1458, 120)], [(800, 230), (900, 246), (1000, 256), (1150, 236), (1240, 224), (1330, 170), (1458, 122)], 52, 6)
    k = length / 640
    return b.moved(at=(0, -815, 180)).moved(np.diag([k * wide, k, k * wide])).moved(turn('z', -out) @ turn('x', up), at)


def wizard(content, drawings, out):
    s = Set(content, '18-GrandSoul', drawings, out, 'burvis', gold_on_red)

    # hood: a slender dragon, no jaw
    head, eyes = dragon(1., None, 3, 1.25)
    at, place = dict(m=turn('x', 4), size=.030), (0, -28, 196)
    s.piece('Helm', [(head.moved(at=place, **at), HEAD)], [(eyes.moved(at=place, **at), HEAD)], lambda p, b, f: 'head' in f and p[:, 2].max() > 190)

    # robe: horns rise from the shoulders over two rows of plates
    def body(s):
        r = pair(plates((23, 0, 166), 3, (0, 50, 100, 150), 12, 12, 62, 3), ARM)
        r += pair(plates((23, 0, 161), 8, (20, 70, 120, 165), 11, 11, 34, 2.5), ARM)
        up = Shape().add(horn(34, 1.3, 58, 34, (27, 0, 164))).add(horn(26, 1.2, 38, 48, (30, 1, 161))).add(horn(19, 1.1, 16, 62, (32, 2, 157)))
        r += pair(up, ARM)
        r.append((spine(s, (154, 145, 136, 127), (9, 11, 10, 8)), lambda p: SPINE1 if p[2] > 133 else SPINE))
        return r
    s.piece('Armor', body)

    def hips(s):
        return pair(plates((0, 1, 121), 14.6, (30, 70, 110, 150), 11, 12, 22, 2, 11.4), (PELVIS, PELVIS))
    s.piece('Pant', hips)

    def hands(s):
        arm = Shape()
        for z, l in ((117, 22), (109, 16)):
            arm.add(fin((28.5 + (120 - z) * .19, 4, z), l, l * .2, up=44, out=22, bend=l * .15))
        return pair(plates((27.6, 0, 121), 8, (0, 60, 120, 180, -120, -60), 9, 9, 22, 2), FOREARM) + pair(arm, FOREARM)
    s.piece('Glove', hands, (), lambda p, b, f: 'gloves' in f and b in FOREARM and beyond(p, s.bones, b) > 11)

    def feet(s):
        r = pair(toes(7, 1.7), TOE)
        return r + pair(Shape().add(fin((10, 6, 24), 12, 3.2, up=44, bend=2)).add(fin((10, 6, 36), 10, 2.8, up=50, bend=1.5)), CALF)
    s.piece('Boot', feet)
    return s


def elf(content, drawings, out):
    s = Set(content, '19-Divine', drawings, out, 'elfa', gold_on_pink)

    # a small dragon as a circlet, two long horns on each side
    head, eyes = dragon(.6, None, 2, 1.5)
    at, place = dict(m=turn('x', 14), size=.0165), (0, -21, 191.5)

    def crown(s):
        r = Shape().add(head.moved(at=place, **at))
        side = Shape().add(horn(24, 1.0, 34, 16, (8.6, -5, 186))).add(horn(19, 1.0, 14, 24, (9.4, -4, 181))).add(horn(13, 1., -6, 30, (9.4, -3, 176)))
        return [(r.add(side.both()), HEAD)]
    s.piece('Helm', crown, [(eyes.moved(at=place, **at), HEAD)], lambda p, b, f: 'test_r' in f)

    def body(s):
        r = pair(plates((21, 0, 164.5), 2.5, (10, 60, 110, 160), 10, 10, 60, 2.5), ARM)
        r += pair(plates((21, 0, 160.5), 7, (0, 40, 80, 120, 170), 9, 9.5, 36, 2.2), ARM)
        r += pair(plates((22, 0, 154), 7.6, (20, 60, 100, 145), 8.5, 9, 24, 2.2), ARM)
        r += pair(horn(22, 1.1, 40, 36, (24, 1, 162)), ARM)
        r.append((spine(s, (152, 144, 136, 128), (7, 8, 7.5, 6)), lambda p: SPINE1 if p[2] > 133 else SPINE))
        return r
    s.piece('Armor', body)

    def hips(s):
        r = pair(plates((0, 1, 118), 13.6, (40, 76), 10, 15, 18, 2, 11), THIGH)
        return r + pair(plates((0, 1, 121), 13.4, (20, 56, 92, 128, 164), 9.5, 9, 26, 2, 10.6), (PELVIS, PELVIS))
    s.piece('Pant', hips, (), lambda p, b, f: 'test2_r' in f.lower())     # the glowing veil cuts through the legs

    def hands(s):
        arm = Shape()
        for z, l in ((116, 16), (109, 12)):
            arm.add(fin((28.5 + (120 - z) * .19, 3, z), l, l * .2, up=44, out=20, bend=l * .15))
        return pair(plates((27.6, 0, 119), 6, (0, 72, 144, 216, 288), 7.5, 8, 20, 1.6), FOREARM) + pair(arm, FOREARM)
    s.piece('Glove', hands, (), lambda p, b, f: 'test_r' in f)

    def feet(s):
        r = pair(toes(6, 1.4), TOE)
        knee = Shape().add(scale(9, 12, 2.2, 2.6).moved(turn('x', 188), (10, -10.5, 58))).add(fin((10, 5, 26), 11, 2.8, up=46, bend=2)).add(fin((10, 5, 38), 9, 2.4, up=52, bend=1.5))
        return r + pair(knee, CALF)
    s.piece('Boot', feet, (), lambda p, b, f: 'test_r' in f)
    return s
