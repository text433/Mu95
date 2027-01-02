"""Modelling kit for plain copies of the MU items.

Every item is built twice by the same code: `hi` carries engraving, wire and rivets;
`lo` is the light mesh the game draws. The first is baked onto the second.
Item space: x = width, y = depth (front), z = length.
"""
import math
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

V = Vector
TAU = 2 * math.pi


def curve(p, t):
    """Catmull-Rom through the points p (numbers or vectors), t in 0..len-1."""
    i = min(int(t), len(p) - 2)
    t -= i
    a, b, c, d = p[max(i - 1, 0)], p[i], p[i + 1], p[min(i + 2, len(p) - 1)]
    return (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t * t + (b * 3 - a - c * 3 + d) * t ** 3) * .5


def resample(p, sub):
    if sub <= 1 or len(p) < 3:
        return list(p)
    n = (len(p) - 1) * sub
    return [curve(p, k / sub) for k in range(n + 1)]


class Build:
    def __init__(self, name, hi=False, unit=1.0):
        self.name, self.hi, self.unit = name, hi, unit
        self.v, self.f, self.m, self.mats = [], [], [], []
        self.dark = {}          # vertex: 0..1, painted shadow in the hi build
        self.weld = False       # join the lofts into one skin

    def slot(self, mat):
        if mat not in self.mats:
            self.mats.append(mat)
        return self.mats.index(mat)

    def loft(self, rings, mat, caps=(True, True), smooth=None):
        """Skin over rings with equal point counts; a ring of one point is a tip.
        mat may be a list, one per side. smooth = (along lo, along hi, round hi)."""
        rings = [[V(p) for p in r] for r in rings]
        n = max(len(r) for r in rings)
        if smooth:
            full = [r if len(r) == n else r * n for r in rings]
            along, around = (smooth[1], smooth[2]) if self.hi else (smooth[0], 1)
            cols = [resample([r[k] for r in full], along) for k in range(n)]
            full = [[c[i] for c in cols] for i in range(len(cols[0]))]
            if around > 1:
                full = [[curve([r[(k + j) % n] for j in (-1, 0, 1, 2)], 1 + s / around) for k in range(n) for s in range(around)] for r in full]
                if isinstance(mat, (list, tuple)):
                    mat = [mat[k % len(mat)] for k in range(n) for _ in range(around)]
                n *= around
            if len(rings[0]) == 1:
                full[0] = rings[0]
            if len(rings[-1]) == 1:
                full[-1] = rings[-1]
            rings = full
        idx = []
        for r in rings:
            idx.append(list(range(len(self.v), len(self.v) + len(r))))
            self.v += r
        side = (lambda k: mat[k % len(mat)]) if isinstance(mat, (list, tuple)) else (lambda k: mat)
        for a, b in zip(idx, idx[1:]):
            for k in range(n):
                j = (k + 1) % n
                if len(a) == 1 and len(b) == 1:
                    continue
                q = (a[0], b[j], b[k]) if len(a) == 1 else (a[k], a[j], b[0]) if len(b) == 1 else (a[k], a[j], b[j], b[k])
                self.f.append(q)
                self.m.append(self.slot(side(k)))
        for r, on, turn in ((idx[0], caps[0], True), (idx[-1], caps[1], False)):
            if on and len(r) > 2:
                self.f.append(tuple(reversed(r)) if turn else tuple(r))
                self.m.append(self.slot(side(0)))

    def mesh(self, points, faces, mat):
        n = len(self.v)
        self.v += [V(p) for p in points]
        self.f += [tuple(n + i for i in f) for f in faces]
        self.m += [self.slot(mat)] * len(faces)

    def patch(self, at, nu, nv, mat, dark=None):
        """Fine sheet at(u, v) -> point, u and v 0..1; dark(u, v) paints a soft shadow."""
        n = len(self.v)
        for j in range(nv + 1):
            for i in range(nu + 1):
                if dark:
                    self.dark[len(self.v)] = dark(i / nu, j / nv)
                self.v.append(V(at(i / nu, j / nv)))
        for j in range(nv):
            for i in range(nu):
                a = n + j * (nu + 1) + i
                self.f.append((a, a + 1, a + nu + 2, a + nu + 1))
                self.m.append(self.slot(mat))

    def tube(self, path, radii, mat, n=6, flat=1.0, side=None, caps=(True, True), sub=2, square=False):
        """Tube along a smooth path. flat squashes it along `side`; square keeps its n edges sharp."""
        path = [V(p) for p in path]
        k = sub if not self.hi else max(sub, 8)
        if len(path) > 2:
            path, radii = resample(path, k), [max(r, 0) for r in resample([float(r) for r in radii], k)]
        if self.hi and not square:
            n = max(n, 18)
        rings = []
        for i, p in enumerate(path):
            t = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
            s = V(side) if side else (V((1, 0, 0)) if abs(t.x) < .9 else V((0, 1, 0)))
            a = (s - t * s.dot(t)).normalized()
            b = t.cross(a)
            r = radii[i]
            if r <= 1e-4 and i in (0, len(path) - 1):
                rings.append([p])
            else:
                r = max(r, 1e-3)
                rings.append([p + (a * math.cos(TAU * (j + .5) / n) * flat + b * math.sin(TAU * (j + .5) / n)) * r for j in range(n)])
        self.loft(rings, mat, caps)

    def freeze(self):
        """Remember the body as it is now; snap() finds points on it."""
        self.tree = BVHTree.FromPolygons(self.v, self.f)

    def snap(self, x, z, side, k=0.0):
        """Point of the frozen body seen from the front (side 1) or back (-1), k above it."""
        p = self.tree.ray_cast(V((x, side * 100, z)), V((0, -side, 0)))[0]
        return V((x, (p.y if p else 0) + side * k, z))

    def line(self, path, r, mat, n=6):
        """Raised line, wire or engraving: only in the hi build."""
        if self.hi:
            path = [V(p) for p in path]
            self.tube(path, [r] * len(path), mat, n, sub=6, square=True)

    def coil(self, z0, z1, r, pitch, wire, mat, phase=0, hand=1):
        """Wire or cord wound round the length axis; r is a number or function of z."""
        if not self.hi:
            return
        turns = abs(z1 - z0) / pitch
        n = int(turns * 20) + 2
        rad = r if callable(r) else (lambda z: r)
        path = []
        for i in range(n):
            z = z0 + (z1 - z0) * i / (n - 1)
            a = phase + hand * TAU * turns * i / (n - 1)
            path.append(V((rad(z) * math.cos(a), rad(z) * math.sin(a), z)))
        self.tube(path, [wire] * n, mat, 6, sub=1, square=True)

    def turned(self, profile, mat, n=10, twist=0, squash=1, facets=False, flutes=0, at=(0, 0)):
        """Turned on the length axis: profile is [(z, radius)]. flutes: grooves in the hi build."""
        if self.hi and not facets:
            n = 48
        rings = []
        for z, r in profile:
            if r <= 0:
                rings.append([V((at[0], at[1], z))])
                continue
            ring = []
            for k in range(n):
                a = TAU * (k + .5) / n + twist
                q = r * (1 - .10 * abs(math.sin(a * flutes / 2))) if flutes and self.hi else r
                ring.append(V((at[0] + q * math.cos(a), at[1] + q * squash * math.sin(a), z)))
            rings.append(ring)
        self.loft(rings, mat)

    def ball(self, at, r, mat, n=6, stretch=(1, 1, 1), only_hi=False):
        if only_hi and not self.hi:
            return
        n = 14 if self.hi else n
        rows = max(3, n // 2)
        rings = [[V(at) + V((0, 0, -r * stretch[2]))]]
        for i in range(1, rows):
            a = math.pi * i / rows
            rings.append([V(at) + V((r * math.sin(a) * math.cos(TAU * k / n) * stretch[0], r * math.sin(a) * math.sin(TAU * k / n) * stretch[1],
                                     -r * math.cos(a) * stretch[2])) for k in range(n)])
        rings.append([V(at) + V((0, 0, r * stretch[2]))])
        self.loft(rings, mat)

    def object(self, sharp=38):
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.v, [], self.f)
        for x in self.mats:
            me.materials.append(bpy.data.materials[x])
        me.polygons.foreach_set('material_index', self.m)
        if self.hi:
            me.attributes.new('dark', 'FLOAT', 'POINT').data.foreach_set('value', [self.dark.get(i, 0.) for i in range(len(self.v))])
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT')
        bpy.context.view_layer.objects.active = ob
        ob.select_set(True)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        if self.weld:
            bpy.ops.mesh.remove_doubles(threshold=.001)
        bpy.ops.mesh.normals_make_consistent(inside=False)
        if not self.hi:
            bpy.ops.mesh.quads_convert_to_tris()
            bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=.006, scale_to_bounds=False)
            bpy.ops.uv.select_all(action='SELECT')
            bpy.ops.uv.pack_islands(rotate=True, margin=.004)
        bpy.ops.object.mode_set(mode='OBJECT')
        me.shade_smooth()
        me.set_sharp_from_angle(angle=math.radians(sharp))
        return ob


# ---------------------------------------------------------------- materials

def rgb(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c) + (1,)


LOOKS = {   # dark, middle, light, worn edge, grain, grain scale, bump, gloss
    'steel':   ('101318', '4a5360', 'b4bfcc', 'e4ebf2', 'brushed', .28, .12, .50),
    'edge':    ('4b5060', 'a2a8bb', 'f3f4fb', 'ffffff', 'brushed', .25, .06, .60),
    'horn':     ('050403', '191512', '4c3a29', '7a5c3c', 'rough', .35, .06, .30),
    'bronze':  ('1d1004', '73491a', 'dba852', 'ffe6ae', 'rough', .8, .30, .45),
    'gold':    ('2b1402', 'a8691a', 'ffd070', 'fff4cc', 'rough', .5, .08, .55),
    'bone':    ('3a2616', 'ab8a62', 'f0dcb8', 'fff6e2', 'rough', .45, .12, .15),
    'tip':     ('5a2c0e', 'c5823f', 'f6cd92', 'fff0d0', 'rough', .4, .06, .35),
    'cork':     ('5b4230', 'c0a78c', 'f6ecdc', 'fffaf0', 'rough', 1.3, .35, .0),
    'wood':    ('170603', '55200f', 'a3522a', 'c67c4c', 'grain', .8, .50, .20),
    'lacquer':  ('120601', '562509', 'a45f26', 'dc9a58', 'rough', .5, .08, .35),
    'leather':  ('040405', '17181b', '4c4f56', '8a8e96', 'rough', .9, .25, .40),
    'wire':     ('0a0d11', '2c353f', '76848f', 'b4c0cc', 'rough', .8, .10, .50),
    'web':     ('140a05', '4c3018', 'a27a4a', 'd0a870', 'rough', .7, .55, .15),
    'enamel':   ('040818', '14265f', '3450a0', '7f97dc', 'rough', .3, .04, .30),
    'glass':    ('040405', '232425', '74777a', 'f2f4f6', 'rough', .25, .02, .90),
    'copper':  ('1f0b03', '8a451b', 'f0a868', 'ffe0bd', 'rough', .8, .20, .45),
    'pewter':   ('050302', '2c1f18', '8d7060', 'f0d8c6', 'rough', .6, .12, .75),
    'ivory':    ('5d5a4c', 'c4bfab', 'fdfbef', 'ffffff', 'brushed', .35, .08, .45),
    'blue':    ('0b1a4a', '3f66c8', 'a9c4ff', 'ffffff', 'brushed', .35, .10, .55),
    'brass':   ('151405', '6f6a22', 'd9d27a', 'fbf7c0', 'rough', .8, .20, .45),
    'stone':   ('050505', '1b1816', '5f544a', '94836f', 'rough', .5, .08, .35),
    'gild':    ('4a2a02', 'd2920f', 'ffd542', 'fff2a6', 'rough', .5, .06, .50),
    'void':    ('000000', '020202', '0a0a0a', '0a0a0a', 'rough', .5, .0, .0),
}
SHADE = {'ivory': '26261c', 'bone': '080403', 'pewter': '0a0605'}      # colour of the painted shadows


GLOWS = {   # deep, body, bright, edge, cracks inside, width of the bright edges
    'amber':  ('5a1500', 'e86a08', 'ffd34a', 'fff3b0', 0., 1.),
    'ruby':   ('5a0204', 'd4120e', 'ff5236', 'ff9a80', 0., 1.),
}


def nodes(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    t = m.node_tree
    t.nodes.clear()

    def add(kind, inputs=(), **props):
        n = t.nodes.new('ShaderNode' + kind)
        for k, v in props.items():
            setattr(n, k, v)
        for k, v in dict(inputs).items():
            if isinstance(v, bpy.types.NodeSocket):
                t.links.new(v, n.inputs[k])
            else:
                n.inputs[k].default_value = v
        return n
    return m, t, add


def ramp(add, value, stops):
    r = add('ValToRGB', {0: value})
    e = r.color_ramp.elements
    e[0].position, e[0].color = stops[0][0], rgb(stops[0][1])
    e[1].position, e[1].color = stops[-1][0], rgb(stops[-1][1])
    for p, c in stops[1:-1]:
        e.new(p).color = rgb(c)
    return r.outputs[0]


def worn(add, radius, lo, hi, amount):
    g = add('NewGeometry').outputs['Normal']
    b = add('Bevel', {'Radius': radius}, samples=4).outputs[0]
    d = add('VectorMath', {0: g, 1: b}, operation='DOT_PRODUCT').outputs['Value']
    return add('MapRange', {'Value': d, 'From Min': lo, 'From Max': hi, 'To Min': 0, 'To Max': amount}).outputs[0]


def materials(unit=1.0):
    """unit: size of a fine detail in item units (1 = a sword)."""
    def maths(add, op, *a):
        return add('Math', dict(enumerate(a)), operation=op).outputs[0]
    for name, (dark, mid, light, wear, grain, scale, bump, gloss) in LOOKS.items():
        m, t, add = nodes(name)
        co = add('TexCoord').outputs['Object']
        k = scale / unit
        noise = add('TexNoise', {'Vector': co, 'Scale': k * .5, 'Detail': 6, 'Roughness': .65}).outputs[0]
        stretch = {'brushed': (k * 5, k * 5, k * .4), 'grain': (k * 2.5, k * 2.5, k * .22)}.get(grain, (k * 1.6,) * 3)
        h = add('TexNoise', {'Vector': add('Mapping', {'Vector': co, 'Scale': stretch}).outputs[0], 'Scale': 1, 'Detail': 6, 'Roughness': .7}).outputs[0]
        bn = add('Bump', {'Height': h, 'Strength': min(1, bump + .001), 'Distance': .7 * unit}).outputs[0]
        # painted light, the same from front and back
        x = add('SeparateXYZ', {'Vector': bn})
        n = add('CombineXYZ', {0: x.outputs[0], 1: maths(add, 'ABSOLUTE', x.outputs[1]), 2: x.outputs[2]}).outputs[0]

        def lit(d):
            return add('VectorMath', {0: n, 1: V(d).normalized()}, operation='DOT_PRODUCT').outputs['Value']
        s = maths(add, 'MULTIPLY_ADD', lit((.30, .70, .55)), .62, 0)
        s = maths(add, 'MULTIPLY_ADD', noise, .32, s)
        if grain == 'grain':
            s = maths(add, 'MULTIPLY_ADD', h, .45, maths(add, 'SUBTRACT', s, .2))
        c = ramp(add, s, [(.10, dark), (.50, mid), (.90, light)])
        ao = add('AmbientOcclusion', {'Distance': 5 * unit}, samples=4).outputs['AO']
        near = add('AmbientOcclusion', {'Distance': 1.0 * unit}, samples=4).outputs['AO']
        w = maths(add, 'MULTIPLY', maths(add, 'MULTIPLY', worn(add, .22 * unit, .985, .80, 1.3), noise), ao)
        c = add('Mix', {0: w, 6: c, 7: rgb(wear)}, data_type='RGBA').outputs[2]
        shine = maths(add, 'POWER', maths(add, 'MAXIMUM', lit((-.30, .62, .72)), 0), 14)
        c = add('Mix', {0: maths(add, 'MULTIPLY', shine, gloss), 6: c, 7: rgb(wear)}, data_type='RGBA').outputs[2]
        shade = add('Attribute', attribute_name='dark').outputs['Fac']
        c = add('Mix', {0: shade, 6: c, 7: rgb(SHADE.get(name, dark))}, data_type='RGBA').outputs[2]
        a = maths(add, 'MULTIPLY', maths(add, 'POWER', ao, 1.1), maths(add, 'POWER', near, .8))
        c = add('Mix', {0: 1.0, 6: c, 7: a}, data_type='RGBA', blend_type='MULTIPLY').outputs[2]
        t.links.new(add('Emission', {'Color': c}).outputs[0], add('OutputMaterial').inputs[0])
    crystal()
    for name, (deep, body, bright, edge, cracks, glow) in GLOWS.items():
        m, t, add = nodes(name)
        co = add('TexCoord').outputs['Object']
        n = add('TexNoise', {'Vector': co, 'Scale': .10 / unit, 'Detail': 3, 'Distortion': 1.0}).outputs[0]
        x = add('SeparateXYZ', {'Vector': add('NewGeometry').outputs['Normal']})
        s = maths(add, 'MULTIPLY_ADD', x.outputs[2], .16, maths(add, 'MULTIPLY_ADD', x.outputs[0], .14, .04))
        s = maths(add, 'MULTIPLY_ADD', n, .55, maths(add, 'ADD', s, .17))
        # cracks and planes inside the stone
        bend = add('VectorMath', {0: co, 1: add('VectorMath', {0: add('TexNoise', {'Vector': co, 'Scale': .12 / unit}).outputs[1], 1: (5 * unit,) * 3}, operation='MULTIPLY').outputs[0]}, operation='ADD').outputs[0]
        cell = add('TexVoronoi', {'Vector': bend, 'Scale': .085 / unit})
        s = maths(add, 'MULTIPLY_ADD', add('SeparateColor', {0: cell.outputs['Color']}).outputs[0], .16, maths(add, 'SUBTRACT', s, .06))
        c = ramp(add, s, [(.18, deep), (.52, body), (.95, bright)])
        crack = add('TexVoronoi', {'Vector': bend, 'Scale': .085 / unit}, feature='DISTANCE_TO_EDGE').outputs[0]
        w = add('MapRange', {'Value': crack, 'From Min': 0, 'From Max': .035, 'To Min': .22, 'To Max': 0}).outputs[0]
        w = maths(add, 'MULTIPLY', w, cracks)
        w = maths(add, 'MAXIMUM', w, worn(add, glow * unit, .9995, .93, .85))
        c = add('Mix', {0: w, 6: c, 7: rgb(edge)}, data_type='RGBA').outputs[2]
        ao = add('AmbientOcclusion', {'Distance': 2 * unit}, samples=4).outputs['AO']
        c = add('Mix', {0: .8, 6: c, 7: ao}, data_type='RGBA', blend_type='MULTIPLY').outputs[2]
        t.links.new(add('Emission', {'Color': c}).outputs[0], add('OutputMaterial').inputs[0])


def crystal(name='bless', r0=10.05, z0=16.8, top=25.1, foot=.2):
    """Jewel of Bless: clear violet, white where the facets meet."""
    m, t, add = nodes(name)

    def maths(op, *a):
        return add('Math', dict(enumerate(a)), operation=op).outputs[0]
    co = add('TexCoord').outputs['Object']
    p = add('SeparateXYZ', {'Vector': co}).outputs
    r = maths('SQRT', maths('MULTIPLY_ADD', p[0], p[0], maths('MULTIPLY', p[1], p[1])))
    a = maths('PINGPONG', maths('ADD', maths('ARCTAN2', p[1], p[0]), TAU), TAU / 12)
    side, along, h = maths('MULTIPLY', r, maths('SINE', a)), maths('MULTIPLY', r, maths('COSINE', a)), maths('SUBTRACT', p[2], z0)

    def near(d, reach, amount):
        return add('MapRange', {'Value': d, 'From Min': 0, 'From Max': reach, 'To Min': amount, 'To Max': 0}, interpolation_type='SMOOTHERSTEP').outputs[0]

    def length(*q):
        return maths('SQRT', maths('ADD', maths('ADD', *[maths('MULTIPLY', x, x) for x in q[:2]]), maths('MULTIPLY', q[2], q[2])))
    corner = length(side, maths('SUBTRACT', r0, along), h)
    w = maths('ADD', near(side, .9, .26), near(maths('ABSOLUTE', h), 1.5, .28))
    w = maths('ADD', w, near(corner, 4.4, .75))
    w = maths('ADD', w, near(maths('SUBTRACT', top, p[2]), 2.6, .9))
    w = maths('ADD', w, near(maths('SUBTRACT', p[2], foot), 5., .3))
    # one tone for each facet, and faint planes inside the stone
    n = add('SeparateXYZ', {'Vector': add('NewGeometry').outputs['Normal']}).outputs
    s = maths('MULTIPLY_ADD', n[2], .10, maths('MULTIPLY_ADD', n[0], .10, .42))
    cell = add('TexVoronoi', {'Vector': co, 'Scale': .13}, feature='F1')
    s = maths('MULTIPLY_ADD', add('SeparateColor', {0: cell.outputs['Color']}).outputs[0], .14, s)
    s = maths('SUBTRACT', s, near(maths('ABSOLUTE', maths('SUBTRACT', maths('ABSOLUTE', h), 4.5)), 3.5, .12))
    c = ramp(add, s, [(.10, '4a3ee0'), (.45, '7468fb'), (.85, 'b4b0ff')])
    c = add('Mix', {0: maths('MINIMUM', w, 1.), 6: c, 7: rgb('fbfaff')}, data_type='RGBA').outputs[2]
    t.links.new(add('Emission', {'Color': c}).outputs[0], add('OutputMaterial').inputs[0])


def bake(hi, lo, size, path, reach, samples=12, over=1):
    """Paint the hi objects onto lo. over=2 bakes double and shrinks."""
    im = bpy.data.images.new(lo.name, size * over, size * over)
    m = bpy.data.materials.new('target')
    m.use_nodes = True
    n = m.node_tree.nodes.new('ShaderNodeTexImage')
    n.image = im
    m.node_tree.nodes.active = n
    lo.data.materials.clear()
    lo.data.materials.append(m)
    lo.data.polygons.foreach_set('material_index', [0] * len(lo.data.polygons))
    lo.visible_shadow = lo.visible_diffuse = lo.visible_glossy = lo.visible_transmission = lo.visible_camera = False
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = False
    sc.view_settings.view_transform = 'Standard'
    bpy.ops.object.select_all(action='DESELECT')
    for ob in hi + [lo]:
        ob.select_set(True)
    bpy.context.view_layer.objects.active = lo
    bpy.ops.object.bake(type='EMIT', margin=8 * over, use_clear=True, use_selected_to_active=True, cage_extrusion=reach, max_ray_distance=reach * 4)
    im.filepath_raw = path
    im.file_format = 'PNG'
    im.save()
    if over > 1:
        im.scale(size, size)
        im.save()
