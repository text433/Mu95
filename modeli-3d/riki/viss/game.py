"""game.py <Content> <modeli-3d> <out>: what the game gets of our models, laid out like its Content folder.

  modeli-3d/spele       models remade by hand, as they are
  modeli-3d/teksturas   redrawn textures, as name-ui.ozj/.ozt (mulinux/ui.patch shows these instead of name)
A phone keeps the textures of a whole map in memory, so they are 256 px here: 4 times
a common 64 px original. The client takes sizes of exactly 2 to 8 times the original.
"""
import os, shutil, sys
from multiprocessing import Pool
from PIL import Image
from mufiles import read, write
MOST = 256


def work(job):
    original, ours, out = job
    w, h = read(original).size
    with Image.open(ours) as im:
        k = min(im.width // w, max(2, MOST // max(w, h)))
        im = im.convert('RGBA' if out.endswith('t') else 'RGB')
        if im.size != (w * k, h * k):
            im = im.resize((w * k, h * k), Image.LANCZOS)
    write(im, out)
    return os.path.getsize(out)


if __name__ == '__main__':
    content, models, out = sys.argv[1:]
    hand = os.path.join(models, 'spele', 'Content')
    shutil.copytree(hand, os.path.join(out, 'Content'), dirs_exist_ok=True)
    done = {os.path.relpath(folder, hand) for folder, _, names in os.walk(hand) if any(n.startswith('own') for n in names)}
    done = {d for d in done if not d.startswith('map')}         # a map keeps the rest of its models, and they need their pictures
    todo = []
    redrawn = os.path.join(models, 'teksturas')
    for folder, _, names in sorted(os.walk(redrawn)):
        rel = os.path.relpath(folder, redrawn)
        if rel in done or 'unused' in rel.split(os.sep):        # hand-made models have their own pictures; the game never shows the rest
            continue
        for n in sorted(names):
            root, ext = os.path.splitext(n[:-len('.webp')])
            todo.append((os.path.join(content, rel, root + ext), os.path.join(folder, n), os.path.join(out, 'Content', rel, root + '-ui' + ext.lower())))
    with Pool() as p:
        sizes = p.map(work, todo, chunksize=16)
    print('%d textures, %.1f MB' % (len(sizes), sum(sizes) / 1e6))
