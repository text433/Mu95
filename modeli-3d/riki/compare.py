"""compare.py out.png: originals above, copies below, both read back from game files."""
import glob, math, os, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, mu
from mathutils import Matrix, Vector
from PIL import Image, ImageDraw, ImageFont
from export_items import ITEMS
OLD = os.path.join(os.environ['MU_ITEMS'], '')
NEW = os.path.join(os.environ['MU_OUT'], '')
NAMES = ['Lightning Sword', 'Larkan Axe', 'Gorgon Staff', 'Dragon Slayer Shield', 'Large Healing Potion', 'Jewel of Bless']
STEP, WALL = 1.45, (58, 62, 70)
bpy.ops.wm.read_factory_settings(use_empty=True)
tmp = tempfile.mkdtemp()
found = mu.picture


def picture(folder, name):      # some originals borrow a texture from another folder
    im = found(folder, name)
    for d in [] if im else glob.glob(OLD + '*/*/'):
        im = im or found(d, name)
    return im


def lightning(ob):      # added light, as the game draws it
    t = ob.data.materials[0].node_tree
    pic = [n for n in t.nodes if n.type == 'TEX_IMAGE'][0]
    e, a, clear = [t.nodes.new('ShaderNode' + k) for k in ('Emission', 'AddShader', 'BsdfTransparent')]
    e.inputs[1].default_value = .6
    t.links.new(pic.outputs[0], e.inputs[0])
    t.links.new(e.outputs[0], a.inputs[0])
    t.links.new(clear.outputs[0], a.inputs[1])
    t.links.new(a.outputs[0], [n for n in t.nodes if n.type == 'OUTPUT_MATERIAL'][0].inputs[0])


mu.picture = picture
for k, (name, (folder, axes)) in enumerate(ITEMS.items()):
    size = None
    spin = Matrix.Rotation(math.radians(22 if name == 'Staff05' else 205), 4, 'Z')
    for row, base in enumerate((OLD, NEW)):
        m, obs = mu.load_object(base + folder + '/' + name + '.bmd', '%s%d' % (name, row), tmp)
        pts = [Vector([v.co.dot(a) for a in axes]) for ob in obs for v in ob.data.vertices]
        lo, hi = [Vector([f(p[i] for p in pts) for i in range(3)]) for f in (min, max)]
        print(name, ('original', 'copy')[row], 'size', [round(x, 1) for x in hi - lo], 'from', [round(x, 1) for x in lo])
        if size is None:
            size, mid = 1.75 / max(hi - lo), (lo + hi) / 2
        for ob, q in zip(obs, m.meshes):
            ob.matrix_world = Matrix.Translation((k * STEP, 0, -row * 2.3)) @ Matrix.Scale(size, 4) @ Matrix.Translation(-(spin @ mid)) @ spin @ Matrix(axes).to_4x4()
            if q.file.lower() in ('sword15_2.jpg', 'ownsword15b.jpg'):
                lightning(ob)
sc = bpy.context.scene
sc.world = bpy.data.worlds.new('w')
sc.world.use_nodes = True
bg = sc.world.node_tree.nodes['Background']
bg.inputs[0].default_value, bg.inputs[1].default_value = (1, 1, 1, 1), .55
for turn, e in (((.9, .3, .4), 2.6), ((1.2, 0, -1), 1)):
    l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'SUN'))
    l.data.energy, l.rotation_euler = e, turn
    sc.collection.objects.link(l)
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
sc.collection.objects.link(cam)
sc.camera = cam
span = STEP * 6.3
cam.data.type, cam.data.ortho_scale = 'ORTHO', span
cam.location, cam.rotation_euler = (STEP * 2.5, -10, -1.15), (math.pi / 2, 0, 0)
sc.render.engine, sc.cycles.samples, sc.view_settings.view_transform = 'CYCLES', 24, 'Standard'
wall = bpy.data.meshes.new('wall')     # a plain wall, so the added light of the sword shows
wall.from_pydata([(x, 5, z) for x, z in ((-9, -9), (20, -9), (20, 9), (-9, 9))], [], [(0, 1, 2, 3)])
paint = bpy.data.materials.new('wall')
paint.use_nodes = True
t = paint.node_tree
e = t.nodes.new('ShaderNodeEmission')
e.inputs[0].default_value = [((c / 255 + .055) / 1.055) ** 2.4 for c in WALL] + [1]
t.links.new(e.outputs[0], [n for n in t.nodes if n.type == 'OUTPUT_MATERIAL'][0].inputs[0])
wall.materials.append(paint)
wall = bpy.data.objects.new('wall', wall)
wall.visible_diffuse = wall.visible_glossy = wall.visible_shadow = False
sc.collection.objects.link(wall)
sc.render.resolution_x, sc.render.resolution_y = 2000, int(2000 * 4.6 / span)
sc.render.filepath = tmp + '/r.png'
bpy.ops.render.render(write_still=True)
r = Image.open(tmp + '/r.png').convert('RGB')
W, H = r.size
o = Image.new('RGB', (W, H + 150), WALL)
d = ImageDraw.Draw(o)
for y, at in ((0, 65), (H // 2, H // 2 + 125)):
    o.paste(r.crop((0, y, W, y + H // 2)), (0, at))
font = lambda s, bold='': ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % bold, s)
d.text((24, 14), 'Oriģināls', font=font(34, '-Bold'), fill='white')
d.text((24, H // 2 + 84), 'Kopija', font=font(34, '-Bold'), fill=(255, 190, 90))
for i, n in enumerate(NAMES):
    d.text((W * (i + .5) / 6, H + 130), n, font=font(24), fill=(225, 228, 232), anchor='mm')
o.save(sys.argv[1])
