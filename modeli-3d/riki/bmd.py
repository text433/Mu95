"""Read and write MU .bmd models (plain and encrypted version 12)."""
import struct
KEY = bytes([0xD1,0x73,0x52,0xF6,0xD2,0x9A,0xCB,0x27,0x3E,0xAF,0x59,0x31,0x37,0xB3,0xE7,0xA2])


def decrypt(data):
    k, out = 0x5E, bytearray(len(data))
    for i, c in enumerate(data):
        out[i] = ((c ^ KEY[i & 15]) - k) & 255
        k = (c + 0x3D) & 255
    return bytes(out)


class Record:
    pass


def text(b):
    return b.split(b'\0')[0].decode('latin1')


def load(path):
    with open(path, 'rb') as f:
        raw = f.read()
    m = Record()
    m.version = raw[3]
    d = decrypt(raw[8:8 + struct.unpack('<I', raw[4:8])[0]]) if m.version == 12 else raw[4:]
    o = 0

    def u(fmt):
        nonlocal o
        r = struct.unpack_from('<' + fmt, d, o)
        o += struct.calcsize('<' + fmt)
        return r

    m.name = text(u('32s')[0])
    nm, nb, na = u('3h')
    m.meshes, m.actions, m.bones = [], [], []
    for _ in range(nm):
        q = Record()
        nv, nn, nt, nf, q.tex = u('5h')
        q.v = [u('hh3f') for _ in range(nv)]
        q.n = [u('hh3fhh') for _ in range(nn)]
        q.t = [u('2f') for _ in range(nt)]
        q.f = []
        for _ in range(nf):
            b = u('64s')[0]
            h = struct.unpack_from('<12h', b, 2)
            q.f.append((h[0:b[0]], h[4:4 + b[0]], h[8:8 + b[0]], b))
        q.file = text(u('32s')[0])
        m.meshes.append(q)
    for _ in range(na):
        a = Record()
        a.keys, a.lock = u('hB')
        a.pos = [u('3f') for _ in range(a.keys)] if a.lock else []
        m.actions.append(a)
    for _ in range(nb):
        b = Record()
        b.dummy = u('B')[0]
        if not b.dummy:
            b.name = text(u('32s')[0])
            b.parent = u('h')[0]
            b.act = [([u('3f') for _ in range(a.keys)], [u('3f') for _ in range(a.keys)]) for a in m.actions]
        m.bones.append(b)
    m.rest = len(d) - o
    return m


def save(m, path):
    """Write version 10 (plain)."""
    o = [b'BMD\x0a', struct.pack('<32s3h', m.name.encode('latin1'), len(m.meshes), len(m.bones), len(m.actions))]
    for q in m.meshes:
        o.append(struct.pack('<5h', len(q.v), len(q.n), len(q.t), len(q.f), q.tex))
        o += [struct.pack('<hh3f', *v) for v in q.v]
        o += [struct.pack('<hh3fhh', *n) for n in q.n]
        o += [struct.pack('<2f', *t) for t in q.t]
        for a, b, c, *_ in q.f:
            o.append(struct.pack('<2B3hh3hh3hh', 3, 0, *a, 0, *b, 0, *c, 0).ljust(64, b'\0'))
        o.append(struct.pack('<32s', q.file.encode('latin1')))
    for a in m.actions:
        o.append(struct.pack('<hB', a.keys, a.lock))
        o += [struct.pack('<3f', *p) for p in a.pos]
    for b in m.bones:
        o.append(struct.pack('<B', b.dummy))
        if not b.dummy:
            o.append(struct.pack('<32sh', b.name.encode('latin1'), b.parent))
            for pos, rot in b.act:
                o += [struct.pack('<3f', *v) for v in pos + rot]
    with open(path, 'wb') as f:
        f.write(b''.join(o))


if __name__ == '__main__':
    import sys
    for p in sys.argv[1:]:
        m = load(p)
        vs = [v[2:] for q in m.meshes for v in q.v]
        print(p.split('item/')[-1], 'v', m.version, 'bones', len(m.bones), 'keys', [a.keys for a in m.actions], 'rest', m.rest,
              'bb', [(round(min(c)), round(max(c))) for c in zip(*vs)],
              [(q.file, len(q.v), len(q.f), {len(f[0]) for f in q.f}) for q in m.meshes])
        if len(m.bones) < 4:
            print('   ', [(b.name, b.parent, b.act[0][0][0], b.act[0][1][0]) if not b.dummy else 'dummy' for b in m.bones])
