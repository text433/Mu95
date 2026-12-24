"""WORK/<name>.blend -> GAME/<folder>/<name>.bmd + .OZJ, <name>.glb in glb/ next to GAME, and the data of the 3D page."""
import io, json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, bmd, mu, bolt
from mathutils import Matrix, Vector
from PIL import Image
from export_items import ITEMS
WORK = os.environ.get('MU_WORK', '/tmp/mu-3d')
GAME = os.path.join(os.environ.get('MU_OUT', os.path.join(WORK, 'spelei')), '')
BASE = os.path.join(os.environ['MU_ITEMS'], '')
view = {}


def jpeg(im, path):
    f = io.BytesIO()
    im.convert('RGB').save(f, 'JPEG', quality=92, subsampling=0)
    with open(path + '.OZJ', 'wb') as g:        # 24 bytes in front, then the JPEG
        g.write(f.getvalue()[:24] + f.getvalue())
    return f.getvalue()


def mesh(faces, inv, turn, number, file):
    """faces: three corners of (vertex key, point, normal, uv) in item space."""
    q = bmd.Record()
    q.tex, q.file = number, file
    q.v, q.n, q.t, q.f = [], [], [], []
    vi, ni, ti = {}, {}, {}
    for f in faces:
        abc = [], [], []
        for key, p, n, uv in f:
            if key not in vi:
                vi[key] = len(q.v)
                q.v.append((0, 0, *(inv @ Vector(p))))
            n = tuple(round(x, 3) for x in turn @ Vector(n))
            if (n, key) not in ni:
                ni[n, key] = len(q.n)
                q.n.append((0, 0, *n, vi[key], 0))
            uv = (round(uv[0], 5), round(1 - uv[1], 5))
            if uv not in ti:
                ti[uv] = len(q.t)
                q.t.append(uv)
            for a, x in zip(abc, (vi[key], ni[n, key], ti[uv])):
                a.append(x)
        q.f.append((*abc, b''))
    return q


def glb(name, parts):
    """The same model for Blender, Unity and other programs: textures inside, front to the viewer."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    turn = Matrix.Rotation(0 if name == 'Staff05' else math.pi, 3, 'Z')     # the skull of the staff looks the other way
    for number, (faces, file, im) in enumerate(parts):
        keys, points = {}, []
        for c in (c for f in faces for c in f):
            if c[0] not in keys:
                keys[c[0]] = len(points)
                points.append(turn @ Vector(c[1]))
        me = bpy.data.meshes.new(file)
        me.from_pydata(points, [], [[keys[c[0]] for c in f] for f in faces])
        layer = me.uv_layers.new()
        for x, c in zip(layer.data, (c for f in faces for c in f)):
            x.uv = c[3][:2]
        me.shade_smooth()
        me.normals_split_custom_set([(turn @ Vector(c[2])).normalized() for f in faces for c in f])
        m = bpy.data.materials.new(file)
        m.use_nodes = True
        t = m.node_tree
        b = [n for n in t.nodes if n.type == 'BSDF_PRINCIPLED'][0]
        b.inputs['Roughness'].default_value = .75
        path = '%s/%s.jpg' % (WORK, file)
        if number:      # lightning: bright is solid, black is see-through
            rgb = im.convert('RGB')
            rgb.putalpha(rgb.convert('HSV').getchannel('V'))
            path = '%s/%s.png' % (WORK, file)
            rgb.save(path)
        pic = t.nodes.new('ShaderNodeTexImage')
        pic.image = bpy.data.images.load(path)
        t.links.new(pic.outputs[0], b.inputs['Base Color'])
        if number:
            t.links.new(pic.outputs[1], b.inputs['Alpha'])
            t.links.new(pic.outputs[0], b.inputs['Emission Color'])
            b.inputs['Emission Strength'].default_value = 1
            m.surface_render_method = 'BLENDED'
        me.materials.append(m)
        bpy.context.scene.collection.objects.link(bpy.data.objects.new(file, me))
    out = os.path.join(os.path.dirname(os.path.dirname(GAME)), 'glb')
    os.makedirs(out, exist_ok=True)
    bpy.ops.export_scene.gltf(filepath='%s/%s.glb' % (out, name), export_format='GLB', export_yup=True, export_animations=False)


for name in sys.argv[1:] or ITEMS:
    folder, axes = ITEMS[name]
    bpy.ops.wm.open_mainfile(filepath='%s/%s.blend' % (WORK, name))
    me = bpy.data.objects['model'].data
    old = bmd.load(BASE + folder + '/' + name + '.bmd')
    to_world = Matrix(axes).transposed()
    assert abs(to_world.determinant() - 1) < 1e-6
    bone = mu.bones(old)[0]
    inv = bone.inverted() @ to_world.to_4x4()
    turn = inv.to_3x3()
    uv = me.uv_layers[0].data
    body = [[(me.loops[l].vertex_index, me.vertices[me.loops[l].vertex_index].co, me.corner_normals[l].vector, uv[l].uv) for l in p.loop_indices] for p in me.polygons]
    os.makedirs(GAME + folder, exist_ok=True)
    stem = 'own' + name.lower()
    parts = [(body, stem, Image.open('%s/%s.png' % (WORK, name)))]
    if name == 'Sword15':       # the lightning is a mesh of its own, the game makes it flicker
        glow = []
        for i, y in enumerate((-3.0, -2.7, 2.5, 2.8)):
            c = [(-4.9, 162.9, 0, 1), (3.9, 162.9, 1, 1), (11.4, 36.6, 1, 0), (-12.4, 36.6, 0, 0)]
            k = [((i, j), (x, y, z), (0, 1 if y > 0 else -1, 0), (u if i % 3 else 1 - u, v if i % 3 else 1 - v)) for j, (x, z, u, v) in enumerate(c)]
            if y < 0:
                k = k[::-1]
            glow += [k[:3], [k[0], k[2], k[3]]]
        parts.append((glow, stem + 'b', bolt.picture()))
    old.meshes, old.name = [], stem
    view[name] = []
    for number, (faces, file, im) in enumerate(parts):
        old.meshes.append(mesh(faces, inv, turn, number, file + '.jpg'))
        jpg = jpeg(im, GAME + folder + '/' + file)
        with open('%s/%s.jpg' % (WORK, file), 'wb') as f:
            f.write(jpg)
        corners = [c for f in faces for c in f]
        view[name].append(dict(file=file + '.jpg', p=[round(x, 2) for c in corners for x in c[1]], n=[round(x, 2) for c in corners for x in c[2]],
                               t=[round(x, 4) for c in corners for x in (c[3][0], 1 - c[3][1])]))
    path = GAME + folder + '/' + name + '.bmd'
    bmd.save(old, path)
    new = bmd.load(path)
    assert new.rest == 0 and len(new.bones) == len(old.bones)
    print(name, 'tris', [len(q.f) for q in new.meshes], 'bytes', os.path.getsize(path), [len(q.n) for q in new.meshes])
    glb(name, [([[(k, tuple(p), tuple(n), tuple(uv)) for k, p, n, uv in f] for f in q], file, im) for q, file, im in parts])
with open(WORK + '/view.json', 'w') as f:
    json.dump(view, f, separators=(',', ':'))
