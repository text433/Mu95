"""make.py [draft] name...: build, bake and save WORK/<name>.blend and .png"""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, kit, items
WORK = os.environ.get('MU_WORK', '/tmp/mu-3d')
os.makedirs(WORK, exist_ok=True)
args = sys.argv[1:]
draft = 'draft' in args
for name in [a for a in args if a != 'draft'] or items.ALL:
    t = time.time()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    hi, lo = kit.Build(name, True), kit.Build(name)
    unit, size, reach = items.ALL[name](hi)
    items.ALL[name](lo)
    kit.materials(unit)
    a, b = hi.object(60), lo.object(38)
    b.name = 'model'
    kit.bake([a], b, size, '%s/%s.png' % (WORK, name), reach, 6 if draft else 16, 1 if draft else 2)
    bpy.data.objects.remove(a)
    bpy.ops.wm.save_as_mainfile(filepath='%s/%s.blend' % (WORK, name))
    print('MADE', name, 'hi', len(hi.f), 'lo tris', len(b.data.polygons), 'verts', len(b.data.vertices), '%.0f s' % (time.time() - t))
