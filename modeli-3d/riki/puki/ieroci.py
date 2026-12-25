"""ieroci.py <Content> <drawings> <out>: the dragon weapons. Each takes the bones of one of the game's own, so that it sits in the hand
the same way: a sword and a staff lie along y with the tip at -y, a shield looks along +x, a bow bends along y and shoots to -z."""
from komplekti import *
from veidi import tube


def pictures(look):
    return (look.file + '.jpg', SIZE), (look.eyes + '.jpg', (64, 64)), (look.embers + '.jpg', (64, 64))


def weapon(content, base, out, name, parts, keep=()):
    """parts: [(shape, picture, choose bone)]; keep: pictures of the old model that stay."""
    m = bmd.load(glob.glob(os.path.join(content, 'item', base + '.bmd'))[0])
    bones = pose(m)
    m.meshes = [q for q in m.meshes if q.file.lower() in keep]
    for shape, (file, size), choose in parts:
        m.meshes.append(mesh(shape, bones, choose if callable(choose) else (lambda p, b=choose: b), file, len(m.meshes), size))
    for i, q in enumerate(m.meshes):
        q.tex = i
    m.name = name
    bmd.save(m, os.path.join(out, name + '.bmd'))
    print(name, sum(len(q.f) for q in m.meshes))


def laid(shape):
    """A sleeve made along z, laid along y."""
    return shape.moved(turn('x', 90))


def grip(a, b, r):
    """A wrapped handle from y = a to y = b."""
    return laid(tube([(0, 0, -a), (0, 0, -(a * .5 + b * .5)), (0, 0, -b)], (r, r * 1.08, r), 7))


def sword(content, drawings, out, look):
    PAGE, EYE, EMBER = pictures(look)
    head, eyes = dragon(.8, 20., 3, .62)
    at, place = dict(size=.043), (0, -60, 19.4)
    s = head.moved(at=place, **at)
    s.add(forged([(-24, 5, -5), (-52, 6.5, -6.5), (-74, 8.5, -7.5), (-88, 14, -8.2), (-90, 9, -8.4), (-112, 9.2, -9), (-124, 14, -9.4), (-126, 9, -9.4), (-152, 9, -9.2), (-176, 7.4, -7.6), (-196, 4, -4.6), (-212, -1, -1)], 2.1))
    s.add(grip(-24, 25, 2.5))
    s.add(spike(15, 4.2, 3.4, 0, 4, METAL, METAL).moved(at=(0, 23, 0)))
    s.add(spike(11, 2.4, 1.6, 4, 4, METAL, BONE).moved(turn('x', 60), (0, 22, 1))).add(spike(11, 2.4, 1.6, -4, 4, METAL, BONE).moved(turn('x', -60), (0, 22, -1)))
    weapon(content, '00-swords/016/Sword17', out, 'SwordPuki01', [(s, PAGE, 0), (eyes.moved(at=place, **at), EYE, 0)])


def staff(content, drawings, out, look):
    PAGE, EYE, EMBER = pictures(look)
    head, eyes = dragon(.8, 34., 3, .9)
    at, place = dict(size=.040), (0, -146, 15.2)
    s = head.moved(at=place, **at)
    s.add(laid(tube([(0, 0, 118), (0, 0, 96), (0, 0, 88), (0, 0, 40), (0, 0, -40), (0, 0, -98)], (5.5, 5, 2.6, 2.2, 2.2, 2), 7)))
    for y, l in ((-84, 17), (-74, 12)):                                         # horns around the neck of the staff
        for a in (45, 135, 225, 315):
            s.add(spike(l, 2.6, 1.6, l * .3, 5, LACQUER, METAL, .5).moved(turn('y', a) @ turn('x', 28), (0, y, 0)))
    s.add(spike(16, 3.4, 2.6, 0, 4, METAL, METAL).moved(at=(0, 97, 0)))
    for a in (0, 120, 240):
        s.add(spike(9, 1.9, 1.3, 2, 4, METAL, BONE).moved(turn('y', a) @ turn('x', 50), (0, 95, 0)))
    orb = ball(6.2, (0, -140, -7))
    weapon(content, '05-staffs/009/Staff10', out, 'StaffPuki01', [(s, PAGE, 0), (eyes.moved(at=place, **at), EYE, 0), (orb, EMBER, 0)])


def shield(content, drawings, out, look):
    PAGE, EYE, EMBER = pictures(look)
    s = shell(60, 114, 0, 0, 26, 2.2, rows=9, cols=6, ridge=.12).moved(at=(0, -3, 62))      # made looking along -y, then turned to +x
    for x, z, a, l in ((21, 50, 34, 36), (26, 30, 62, 27)):                    # horns at its shoulders
        s.add(spike(l, l * .19, l * .13, l * .22, 5, LACQUER, METAL, .40).moved(turn('y', a) @ turn('x', 90), (x, 1.2 + .006 * x * x, z)).both())
    head, eyes = dragon(.8, 16., 3, 1.1)
    at, place = dict(m=turn('x', 28), size=.043), (0, -48, 32)
    s.add(head.moved(at=place, **at))
    m, to = turn('z', 90), (14, 0, 6)
    weapon(content, '06-shields/012/Shield13', out, 'ShieldPuki01', [(s.moved(m, to), PAGE, 0), (eyes.moved(at=place, **at).moved(m, to), EYE, 0)])


def pink(old, level):
    r, g, b = old[..., 0], old[..., 1], old[..., 2]
    return np.maximum(smooth(r - b, .05, .15), smooth(np.minimum(r, b) - g, .16, .28) * .9) * smooth(level, .10, .2)


def bow(content, drawings, out, look):
    PAGE, EYE, EMBER = pictures(look)
    folder = os.path.join(content, 'item', '04-bows', '017')
    m = bmd.load(os.path.join(folder, 'Bow18.bmd'))
    bones = pose(m)
    q = m.meshes[2]
    P = [bones[v[0]][:3] @ [*v[2:5], 1] for v in q.v]
    stuff = Stuff(drawings, look)
    old = Image.open(os.path.join(REDRAWN, 'item', '04-bows', '017', 'Ebow4.OZJ.webp')).convert('RGB')
    repaint(stuff, old, pink).save(os.path.join(out, 'ownpukuloks.png'))
    q.file = 'ownpukuloks.jpg'
    limb = {b: np.mean([p[1] for p, v in zip(P, q.v) if v[0] == b]) for b in {v[0] for v in q.v}}
    left, right = min(limb, key=limb.get), max(limb, key=limb.get)
    head, eyes = dragon(.6, 14., 3, .9)
    # a head on each limb, looking outwards; the drawing's up is the bow's front (-z)
    at = dict(size=.047)
    s, e = [], []
    for side, b in ((-1, left), (1, right)):
        r = np.diag([1., -side, 1]) @ np.diag([1., 1, -1]) @ turn('x', -24)
        place = (0, side * 78, -50)
        s.append((head.moved(r, place, **at), b))
        e.append((eyes.moved(r, place, **at), b))
    m.meshes = [q for q in m.meshes if q.file.lower() not in ('ebow_r.jpg',)]
    for shape, b in s:
        m.meshes.append(mesh(shape, bones, lambda p, b=b: b, *(PAGE[0], len(m.meshes), PAGE[1])))
    for shape, b in e:
        m.meshes.append(mesh(shape, bones, lambda p, b=b: b, *(EYE[0], len(m.meshes), EYE[1])))
    for i, q in enumerate(m.meshes):
        q.tex = i
    m.name = 'BowPuki01'
    bmd.save(m, os.path.join(out, 'BowPuki01.bmd'))
    for f in ('bow01.ozj', 'bow05.ozt'):
        found = [p for p in glob.glob(os.path.join(content, 'item', '04-bows', '*', '*')) if os.path.basename(p).lower() == f]
        shutil.copyfile(found[0], os.path.join(out, os.path.basename(found[0])))
    print('BowPuki01', sum(len(q.f) for q in m.meshes), limb)


MADE = ((sword, 'knight'), (shield, 'knight'), (staff, 'wizard'), (bow, 'elf'))

if __name__ == '__main__':
    from lapa import ember
    content, drawings, out = sys.argv[1:4]
    os.makedirs(out, exist_ok=True)
    for look in LOOKS.values():
        s = Stuff(drawings, look)
        page(s, os.path.join(out, look.file + '.png'))
        eye(s, os.path.join(out, look.eyes + '.png'))
        ember(s, os.path.join(out, look.embers + '.png'))
    for make, name in MADE:
        make(content, drawings, out, LOOKS[name])
