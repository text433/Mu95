"""game.py <Content> <modeli-3d> <out>: what the game gets of our models, laid out like its Content folder.

  modeli-3d/spele       models remade by hand, as they are
  modeli-3d/teksturas   redrawn textures, as name-ui.ozj/.ozt (mulinux/ui.patch shows these instead of name)
A phone keeps the textures of a whole map in memory, so they are 256 px here: 4 times
a common 64 px original. What heroes wear is seen from nearest, in the hand-sized bag and zoomed in: its
large pictures (128 px) come at 512. Fire and lightning are as large as the hero when a spell
is cast, so those few come at 512 too, 256 for every frame of a strip. The client takes sizes of exactly 2 to 8 times the original.
"""
import glob, os, shutil, sys
from multiprocessing import Pool
from PIL import Image
from mufiles import read, write
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import bmd
MOST = 256
FIRES = {'fire01', 'fire02', 'fire04', 'flame01', 'lightning', 'jointthunder01', 'jointspirit01', 'thunder01', 'spark', 'typhoon', 'shiny03'}        # effect/sprite and Storm01, riki/burvestibas.py


def work(job):
    original, ours, out = job
    w, h = read(original).size
    with Image.open(ours) as im:
        most = MOST * 2 if '/set/' in out.replace(os.sep, '/') and max(w, h) >= 128 else MOST
        if os.path.basename(os.path.dirname(out)) in ('sprite', 'Storm01') and os.path.basename(out).split('-ui.')[0].lower() in FIRES:
            most = MOST * 2 if w == h else MOST * 4
        k = min(im.width // w, max(2, most // max(w, h)))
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
    still = {q.file.rsplit('.', 1)[0].lower() for d in done if d.startswith('item') for p in glob.glob(os.path.join(hand, d, '*.[bB][mM][dD]')) for q in bmd.load(p).meshes}      # some of them keep an old picture too: an arrow, its feathers
    todo = []
    redrawn = os.path.join(models, 'teksturas')
    for folder, _, names in sorted(os.walk(redrawn)):
        rel = os.path.relpath(folder, redrawn)
        if 'unused' in rel.split(os.sep):        # the game never shows these
            continue
        for n in sorted(names):
            root, ext = os.path.splitext(n[:-len('.webp')])
            if rel in done and root.lower() not in still:        # hand-made models have their own pictures
                continue
            todo.append((os.path.join(content, rel, root + ext), os.path.join(folder, n), os.path.join(out, 'Content', rel, root + '-ui' + ext.lower())))
    with Pool() as p:
        sizes = p.map(work, todo, chunksize=16)
    print('%d textures, %.1f MB' % (len(sizes), sum(sizes) / 1e6))
