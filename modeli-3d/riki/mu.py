"""MU .bmd <-> Blender helpers."""
import io, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix, Vector
import bmd


def bone_matrix(pos, rot):
    m = (Matrix.Rotation(rot[2], 4, 'Z') @ Matrix.Rotation(rot[1], 4, 'Y') @ Matrix.Rotation(rot[0], 4, 'X'))
    return Matrix.Translation(pos) @ m


def bones(model):
    out = []
    for b in model.bones:
        if b.dummy:
            out.append(Matrix())
            continue
        m = bone_matrix(b.act[0][0][0], b.act[0][1][0])
        out.append(out[b.parent] @ m if b.parent >= 0 else m)
    return out


def picture(folder, name):
    from PIL import Image
    stem, ext = name.lower().rsplit('.', 1)
    want = stem + ('.ozj' if ext == 'jpg' else '.ozt')
    for f in os.listdir(folder):
        if f.lower() == want:
            raw = open(os.path.join(folder, f), 'rb').read()
            return Image.open(io.BytesIO(raw[24 if ext == 'jpg' else 4:])).convert('RGBA')


def load_object(path, name, tmp):
    m = bmd.load(path)
    mats = bones(m)
    root = []
    for i, q in enumerate(m.meshes):
        co = [mats[v[0]] @ Vector(v[2:]) for v in q.v]
        me = bpy.data.meshes.new(name)
        me.from_pydata(co, [], [f[0] for f in q.f])
        uv = me.uv_layers.new()
        k = 0
        for f in q.f:
            for c in range(len(f[0])):
                u, v = q.t[f[2][c]]
                uv.data[k].uv = (u, 1 - v)
                k += 1
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        im = picture(os.path.dirname(path), q.file)
        if im:
            p = os.path.join(tmp, '%s_%d.png' % (name, i))
            im.save(p)
            t = mat.node_tree.nodes.new('ShaderNodeTexImage')
            t.image = bpy.data.images.load(p)
            b = mat.node_tree.nodes['Principled BSDF']
            b.inputs['Roughness'].default_value = .6
            mat.node_tree.links.new(t.outputs[0], b.inputs['Base Color'])
            if q.file.lower().endswith('tga'):
                mat.node_tree.links.new(t.outputs[1], b.inputs['Alpha'])
        me.materials.append(mat)
        root.append(ob)
    return m, root
