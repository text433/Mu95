"""library.py <Content> <modeli-3d> <out> <part>...: every game model as a .glb with its sharper textures.

Shapes, bones and animations are the game's own, to the vertex. Models remade by hand
(modeli-3d/spele) take the place of the originals. Units: 100 of the game's are 1 m.
"""
import glob, io, json, os, re, struct, sys, tomllib
from multiprocessing import Pool
import numpy as np
from PIL import Image
sys.path.insert(1, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import bmd
from mufiles import read
CONTENT, OURS, OUT = [os.path.join(a, '') for a in sys.argv[1:4]] if len(sys.argv) > 4 else ('', '', '')
KEY = .16       # seconds from one animation key to the next: the game's usual speed
# Meshes that the game adds to the picture as light (Entity_Reset.cpp): {item number: texture number}, -2 = all.
LIGHT = {(0, 5): 1, (0, 10): 1, (0, 13): 1, (0, 14): 1, (0, 31): 1, (2, 4): 1, (2, 5): 0, (2, 6): 1, (3, 0): 1, (4, 6): -2, (4, 13): -2,
         (4, 14): -2, (4, 16): -2, (5, 0): 2, (5, 5): 2, (5, 6): -2, (5, 7): 1, (5, 8): -2, (5, 9): 1, (6, 12): 1, (6, 13): 1,
         (6, 14): 1, (12, 0): 0, (12, 3): 0, (12, 4): 0, (12, 5): 0, (13, 0): 1}
LIGHT_FILES = {'elfin_wing', 'fairy2', 'lpwing'}        # and the same on other models


def toml(path):
    try:
        with open(path, 'rb') as f:
            return tomllib.load(f)
    except (OSError, tomllib.TOMLDecodeError):
        return {}


def euler(r):
    """Game angles (n, 3) -> quaternions (n, 4) as x y z w."""
    c, s = np.cos(np.asarray(r) / 2), np.sin(np.asarray(r) / 2)
    (cx, cy, cz), (sx, sy, sz) = c.T, s.T
    return np.stack([sx * cy * cz - cx * sy * sz, cx * sy * cz + sx * cy * sz, cx * cy * sz - sx * sy * cz, cx * cy * cz + sx * sy * sz], -1)


def matrix(p, q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), p[0]],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), p[1]],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y), p[2]], [0, 0, 0, 1]])


class Glb:
    def __init__(self):
        self.j = {'asset': {'version': '2.0', 'generator': 'mu95 modeli-3d'}, 'buffers': [], 'bufferViews': [], 'accessors': []}
        self.b = bytearray()

    def view(self, data, **kw):
        self.b += b'\0' * (-len(self.b) % 4)
        self.j['bufferViews'].append({'buffer': 0, 'byteOffset': len(self.b), 'byteLength': len(data), **kw})
        self.b += data
        return len(self.j['bufferViews']) - 1

    def array(self, a, kind, bounds=False, **kw):
        a = np.ascontiguousarray(a)
        code = {'f4': 5126, 'u4': 5125, 'u2': 5123, 'u1': 5121, 'i2': 5122}[a.dtype.str[1:]]
        acc = {'bufferView': self.view(a.tobytes()), 'componentType': code, 'count': len(a), 'type': kind, **kw}
        if bounds:
            acc.update(min=np.atleast_1d(a.min(0)).tolist(), max=np.atleast_1d(a.max(0)).tolist())
        self.j['accessors'].append(acc)
        return len(self.j['accessors']) - 1

    def add(self, key, value):
        self.j.setdefault(key, []).append(value)
        return len(self.j[key]) - 1

    def save(self, path):
        self.b += b'\0' * (-len(self.b) % 4)
        self.j['buffers'] = [{'byteLength': len(self.b)}]
        head = json.dumps(self.j, separators=(',', ':'), ensure_ascii=False).encode()
        head += b' ' * (-len(head) % 4)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(struct.pack('<3I2I', 0x46546C67, 2, 28 + len(head) + len(self.b), len(head), 0x4E4F534A) + head + struct.pack('<2I', len(self.b), 0x4E4942) + self.b)


FILES = {}


def pictures():
    """All texture files by lower case name: a model may use one of another folder."""
    if not FILES:
        for root in (CONTENT, OURS + 'spele/Content/'):
            for p in sorted(glob.glob(root + '**/*', recursive=True)):
                if p.lower().endswith(('.ozj', '.ozt')) and not re.search(r'-(hd|ui)\.', p.lower()):
                    FILES.setdefault(os.path.basename(p).lower(), []).append(p)
    return FILES


def picture(folder, name):
    stem, ext = os.path.splitext(name.replace('\\', '/').split('/')[-1].lower())
    kinds = ('.ozt', '.ozj') if ext == '.tga' else ('.ozj', '.ozt')
    near = [p for k in kinds for p in pictures().get(stem + k, [])]
    if not near:
        return None
    # the one that shares most of the path with the model
    best = max(near, key=lambda p: len(os.path.commonprefix([os.path.dirname(p) + '/', folder + '/'])))
    ours = OURS + 'teksturas/' + os.path.relpath(best, CONTENT) + '.webp'
    if best.startswith(CONTENT) and os.path.exists(ours):
        with Image.open(ours) as im:
            return im.convert('RGBA' if best.lower().endswith('t') else 'RGB')
    return read(best)


def convert(job):
    path, out, light = job
    try:
        m = bmd.load(path)
    except Exception as e:
        return 'FAILED %s: %r' % (path, e)
    folder, g, missing = os.path.dirname(path), Glb(), []
    # bones: rest pose = first key of the first action
    local, world = [], []
    for b in m.bones:
        if b.dummy or not b.act:
            local.append((np.zeros(3), np.array([0, 0, 0, 1.])))
        else:
            local.append((np.array(b.act[0][0][0]), euler([b.act[0][1][0]])[0]))
        up = -1 if b.dummy else b.parent
        world.append((world[up] if 0 <= up < len(world) else np.eye(4)) @ matrix(*local[-1]))
    moving = sum(a.keys for a in m.actions) > 1
    turn = {'rotation': [-.5 ** .5, 0, 0, .5 ** .5], 'scale': [.01] * 3}        # the game's up is z, glTF's is y
    prims = []
    for q in m.meshes:
        if not q.f or q.file.lower().startswith('hide'):
            continue
        # one glTF vertex for each different corner
        corner, tri, seen = [], [], {}
        for f in q.f:
            c = [seen.setdefault(k, len(seen)) for k in zip(f[0], f[1], f[2])]
            tri += [(c[0], c[i], c[i + 1]) for i in range(1, len(c) - 1)]
        corner = np.array(list(seen))
        bone = np.array([v[0] for v in q.v])[corner[:, 0]].clip(0, max(0, len(world) - 1))
        W = np.array(world or [np.eye(4)])[bone]
        co = np.array([v[2:5] for v in q.v], float)[corner[:, 0]]
        no = np.array([n[2:5] for n in q.n], float)[corner[:, 1].clip(0, len(q.n) - 1)]
        co = np.einsum('nij,nj->ni', W[:, :3, :3], co) + W[:, :3, 3]
        no = np.einsum('nij,nj->ni', W[:, :3, :3], no)
        size = np.linalg.norm(no, axis=1, keepdims=True)
        no = np.where(size > 1e-6, no / np.maximum(size, 1e-6), [0, 0, 1])
        uv = np.array(q.t, 'f4')[corner[:, 2]]
        at = {'POSITION': g.array(co.astype('f4'), 'VEC3', True), 'NORMAL': g.array(no.astype('f4'), 'VEC3'), 'TEXCOORD_0': g.array(uv, 'VEC2')}
        if moving:
            j = np.zeros((len(corner), 4), 'u2')
            j[:, 0] = bone
            w = np.zeros((len(corner), 4), 'f4')
            w[:, 0] = 1
            at.update(JOINTS_0=g.array(j, 'VEC4'), WEIGHTS_0=g.array(w, 'VEC4'))
        name = os.path.splitext(q.file)[0]
        mat = {'name': name, 'doubleSided': True, 'pbrMetallicRoughness': {'metallicFactor': 0, 'roughnessFactor': .7}}
        im = picture(folder, q.file)
        if im is None:
            missing.append(q.file)
            mat['pbrMetallicRoughness']['baseColorFactor'] = [.5, .5, .5, 1]
        else:
            glow = light in (-2, q.tex) or name.lower().endswith('_r') or name.lower() in LIGHT_FILES
            if '/effect/' in path and im.mode == 'RGB':     # spells: whatever has a black border is light
                a = np.asarray(im).max(2)
                glow = glow or np.median(np.concatenate([a[0], a[-1], a[:, 0], a[:, -1]])) < 20
            f = io.BytesIO()
            if glow:            # added light: black is clear
                a = np.asarray(im.convert('RGB')).astype(float)
                top = a.max(2, keepdims=True)
                im = Image.fromarray(np.concatenate([a / np.maximum(top, 1) * 255, top], 2).astype(np.uint8))
            if 'A' in im.getbands() and im.getchannel('A').getextrema()[0] < 250:
                im.save(f, 'PNG')
                mat.update({'alphaMode': 'BLEND'} if glow else {'alphaMode': 'MASK', 'alphaCutoff': .25})
            else:
                im.convert('RGB').save(f, 'JPEG', quality=90)
            t = g.add('textures', {'sampler': 0, 'source': g.add('images', {'bufferView': g.view(f.getvalue()), 'mimeType': 'image/png' if f.getvalue()[:1] == b'\x89' else 'image/jpeg'})})
            mat['pbrMetallicRoughness']['baseColorTexture'] = {'index': t}
            if glow:
                mat.update(emissiveTexture={'index': t}, emissiveFactor=[1, 1, 1])
        prims.append({'attributes': at, 'indices': g.array(np.array(tri).reshape(-1).astype('u2' if len(corner) < 65535 else 'u4'), 'SCALAR'), 'material': g.add('materials', mat)})
    if not prims:
        return 'empty %s' % path
    if 'textures' in g.j:
        g.j['samplers'] = [{'magFilter': 9729, 'minFilter': 9987, 'wrapS': 10497, 'wrapT': 10497}]
    title = os.path.splitext(os.path.basename(path))[0]
    g.j['meshes'] = [{'name': title, 'primitives': prims}]
    root = {'name': title, **turn}
    nodes = g.j['nodes'] = [root]
    if not moving:
        root['mesh'] = 0
        g.j['scenes'] = [{'nodes': [0]}]
    else:
        first, kids = 1, {}
        for i, (b, (p, r)) in enumerate(zip(m.bones, local)):
            nodes.append({'name': 'bone%d' % i if b.dummy else b.name or 'bone%d' % i, 'translation': p.tolist(), 'rotation': r.tolist()})
            up = -1 if b.dummy else b.parent
            kids.setdefault(up + first if 0 <= up < i else 0, []).append(i + first)
        for k, v in kids.items():
            nodes[k]['children'] = v
        inv = np.linalg.inv(np.array(world)).transpose(0, 2, 1).astype('f4').reshape(-1, 16)
        g.j['skins'] = [{'joints': [i + first for i in range(len(m.bones))], 'inverseBindMatrices': g.array(inv, 'MAT4'), 'skeleton': 0}]
        nodes.append({'name': title + ' mesh', 'mesh': 0, 'skin': 0})
        g.j['scenes'] = [{'nodes': [0, len(nodes) - 1]}]
        times = {}
        for a, act in enumerate(m.actions):
            if act.keys < 2:
                continue
            if act.keys not in times:
                times[act.keys] = g.array((np.arange(act.keys) * KEY).astype('f4'), 'SCALAR', True)
            chan, samp = [], []

            def track(node, what, values, kind, **kw):
                samp.append({'input': times[act.keys], 'output': g.array(values, kind, **kw)})
                chan.append({'sampler': len(samp) - 1, 'target': {'node': node, 'path': what}})
            for i, b in enumerate(m.bones):
                if b.dummy:
                    continue
                pos, rot = np.array(b.act[a][0]), euler(b.act[a][1])
                if act.lock and i == 0:         # the game moves the figure itself
                    pos = pos.copy()
                    pos[:, :2] = pos[0, :2]
                if np.abs(pos - local[i][0]).max() > 1e-3:
                    track(i + first, 'translation', pos.astype('f4'), 'VEC3')
                for k in range(1, len(rot)):    # the short way round
                    if rot[k] @ rot[k - 1] < 0:
                        rot[k] = -rot[k]
                if np.abs(np.abs(rot @ local[i][1]) - 1).max() > 1e-7:
                    track(i + first, 'rotation', np.round(rot * 32767).astype('i2'), 'VEC4', normalized=True)
            if chan:
                g.add('animations', {'name': 'action%03d' % a, 'channels': chan, 'samplers': samp})
    g.save(out)
    return '%s%s' % (out, ' MISSING ' + ', '.join(missing) if missing else '')


def jobs(parts):
    spawn = toml(CONTENT + 'monster/spawn.toml').get('spawn', {})
    glow = {}
    for s in spawn.values():
        if 'blend_mesh' in s and 'resource' in s:
            glow[s.get('load'), s['resource']] = s['blend_mesh']
    for part in parts:
        for p in sorted(glob.glob(CONTENT + part + '/**/*', recursive=True)):
            if not p.lower().endswith('.bmd') or '-hd.' in p.lower():
                continue
            rel = os.path.relpath(p, CONTENT)
            info = {}
            for t in glob.glob(glob.escape(os.path.dirname(p)) + '/*.toml'):
                info.update(toml(t))
            light = LIGHT.get((info.get('section'), info.get('index')), -1)
            if part == 'monster':
                n = re.fullmatch(r'monster(\d+)', os.path.splitext(os.path.basename(p))[0].lower())
                light = glow.get(('monster', int(n[1]) - 1), -1) if n else -1
            same = [x for x in os.listdir(os.path.dirname(p)) if x.lower().endswith('.bmd') and '-hd.' not in x.lower()]
            name = os.path.splitext(rel)[0]
            if info.get('name') and len(same) == 1:
                name = os.path.dirname(rel) + ' ' + re.sub(r'[^\w \'()+-]', '', info['name'])
            ours = OURS + 'spele/Content/' + rel
            yield (ours if os.path.exists(ours) else p), OUT + name + '.glb', (1 if 'Sword15' in rel else -1) if os.path.exists(ours) else light


if __name__ == '__main__':
    pictures()
    with Pool(int(os.environ.get('MU_JOBS', os.cpu_count()))) as pool:
        for r in pool.imap_unordered(convert, list(jobs(sys.argv[4:]))):
            if ' MISSING ' in r or not r.endswith('.glb'):
                print(r, flush=True)
