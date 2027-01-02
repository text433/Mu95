#!/usr/bin/env python3
"""apgerbs.py <Content> <out Content> [12-Wind | 12-Wind/ArmorElf03.bmd ...]: armour, trousers, gloves and boots made the way of the helmets (kiveres.py).

Round shells, relief from the redrawn picture, rolled edges.  The heroes share one skeleton (Player.bmd), so there can be no new bones: an edge between two
bones stays whole and the joints bend as before.  Cloth cut out of a picture (.tga) is only rounded.
FULL=1 leaves all points in, for a quick look.
"""
import os, sys
here = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [here]
import kiveres, bmd
from PIL import Image
from jajamie import fewer
USUAL = dict(kiveres.USUAL, rim=.42, step=1.3, deep=.4, tone=.5)
TGA = dict(rim=0, metal=('upper', 'boots', 'gloves', 'lower'))                  # sets whose plates themselves are .tga
TABLE = {'02-Pad': {}, '15-StormCrow': TGA, '20-ThunderHawk': TGA, '10-Vine': {}, '11-Silk': {}, '12-Wind': {}, '13-Spirit': {}, '16-BlackDragon': {}, '17-DarkPhoenix': dict(deep=.28, fine=5.), '18-GrandSoul': dict(deep=.3, fine=5.), '19-Divine': {}, '21-GreatDragon': {}}
ONE = {'11-Silk/ArmorElf02.bmd': dict(round=.7, crease=150), '21-GreatDragon/ArmorMale22.bmd': dict(far=.2, turn=.42)}                     # the collar folds over the back, but is one piece with it


def make(content, out, f):
    d = os.path.dirname(f); m = bmd.load(os.path.join(content, 'set', f)); how = {**USUAL, **TABLE.get(d, {}), **ONE.get(f, {})}; was = [len(q.f) for q in m.meshes]; shelf = os.path.join(kiveres.REDRAWN, d)
    for q in m.meshes:
        n = q.file.lower().rsplit('.', 1)[0]; flat = q.file.lower().endswith('.tga'); pic = next((x for x in os.listdir(shelf) if x.lower().startswith(n + ('.ozt' if flat else '.ozj'))), None)
        if n.startswith(kiveres.KEEP) or n.endswith('_r') or flat and not n.startswith(how.get('metal', 'none')) or not pic: kiveres.shell(m, q, 75).cut(4., 2).store(q, steps=1); continue
        kiveres.helmet(m, q, Image.open(os.path.join(shelf, pic)).convert('RGB'), how)
    full = sum(len(q.f) for q in m.meshes)
    small = f.split('/')[1].startswith(('Boot', 'Glove'))                                     # seen from farther than they are big
    if not os.environ.get('FULL'): fewer(m, far=.22 if small else how['far'], turn=.45 if small else how['turn'], dots=8. if small else 5.)
    os.makedirs(os.path.join(out, 'set', d), exist_ok=True); bmd.save(m, os.path.join(out, 'set', f)); print(f, was, full, [len(q.f) for q in m.meshes], flush=True)


if __name__ == '__main__':
    content, out = sys.argv[1:3]; kiveres.Skin.stiff = True
    for x in sys.argv[3:] or TABLE:
        for f in [x] if x.endswith('.bmd') else [x + '/' + y for y in sorted(os.listdir(os.path.join(content, 'set', x))) if y.lower().endswith('.bmd') and not y.startswith('Helm')]: make(content, out, f)
