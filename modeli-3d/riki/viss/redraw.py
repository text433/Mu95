"""redraw.py <Content> <out> <part>...: every texture of Content/<part> redrawn sharper, as <out>/<path>.webp.

The start is the client's own 2x picture ("-hd") where there is one. The result is up to
8 times the original and 512 px at most, and shrunk back it is the original again.
MU_SHARD=i/n does only that share of the work, MU_JOBS sets the number of processes.
"""
import glob, hashlib, os, shutil, sys, time
from multiprocessing import Pool
import numpy as np
from PIL import Image
from mufiles import read
from sr import up4


def true_to(base, x, k, rounds=4):
    """Keep x (k times larger) the same picture as base: shrunk back it must give base again."""
    b, y = np.asarray(base.convert('RGB'), np.float32), np.asarray(x, np.float32)
    h, w = b.shape[:2]
    for _ in range(rounds):
        d = b - y.reshape(h, k, w, k, 3).mean((1, 3))
        y = (y + np.stack([np.asarray(Image.fromarray(d[..., c]).resize((w * k, h * k), Image.BICUBIC)) for c in range(3)], -1)).clip(0, 255)
    return Image.fromarray((y + .5).astype(np.uint8))


def larger(path):
    root, ext = os.path.splitext(path)
    for e in (ext, ext.lower(), ext.upper()):
        if os.path.exists(root + '-hd' + e):
            return root + '-hd' + e


def redraw(path):
    base = read(path)
    w, h = base.size
    k = min(8, 512 // max(w, h))
    if min(w, h) < 8 or k < 2:
        return
    src, hd = base, larger(path)
    small = max(w, h) <= 32             # too little to go on: the net would invent things
    if hd and k >= 4 and not small:
        src = read(hd)
        if src.size != (2 * w, 2 * h):
            src = base
    x = up4(src)
    if small:
        x = Image.blend(x, base.convert('RGB').resize(x.size, Image.BICUBIC), .4)
    if x.size != (k * w, k * h):
        x = x.resize((k * w, k * h), Image.LANCZOS)
    x = true_to(base, x, k)
    if 'A' in src.getbands():
        x.putalpha(up4(Image.merge('RGB', [src.getchannel('A')] * 3)).convert('L').resize(x.size, Image.LANCZOS))
    return x


def work(job):
    out, content, paths = job
    t = time.time()
    names = [os.path.join(out, os.path.relpath(p, content) + '.webp') for p in paths]
    if all(os.path.exists(n) for n in names):
        return
    try:
        x = redraw(paths[0])
        if x is None:
            return
        for n in names:
            os.makedirs(os.path.dirname(n), exist_ok=True)
        x.save(names[0], 'WEBP', quality=90, method=6)
        for n in names[1:]:
            shutil.copyfile(names[0], n)
    except Exception as e:
        return '%s: %r' % (paths[0], e)
    print('%5.1f s %s %s x%d' % (time.time() - t, names[0], x.size, len(names)), flush=True)


def jobs(content, out, parts):
    """Same picture under several names: drawn once. The largest come first, so that all shares take as long."""
    same = {}
    for part in parts:
        for p in sorted(glob.glob(os.path.join(content, part, '**', '*'), recursive=True)):
            if p.lower().endswith(('.ozj', '.ozt')) and '-hd.' not in p.lower():
                key = hashlib.sha1()
                for f in filter(None, (p, larger(p))):
                    with open(f, 'rb') as d:
                        key.update(d.read())
                same.setdefault(key.hexdigest(), []).append(p)

    def cost(paths):
        w, h = read(larger(paths[0]) or paths[0]).size
        return -w * h, paths[0]
    todo = sorted(same.values(), key=cost)
    i, n = map(int, os.environ.get('MU_SHARD', '0/1').split('/'))
    return [(out, content, paths) for paths in todo[i::n]]


if __name__ == '__main__':
    content, out, *parts = sys.argv[1:]
    bad = 0
    with Pool(int(os.environ.get('MU_JOBS', os.cpu_count()))) as p:
        for r in p.imap_unordered(work, jobs(content, out, parts)):
            if r:
                bad += 1
                print('FAILED', r, flush=True)
    sys.exit(bad > 0)
