"""augi.py <Content> <out Content>: the bushes, creepers and ferns of the Arena (Object32 to Object37) and of Tarkan (Object16 to Object20).

They are the same plants as Grass01 to Grass06 of Lorencia, so they get the same single leaves and blades (krumi.py) and fronds (paparde.py); the pictures
are made from the map's own ones, because the creeper of Tarkan is dry and pale.
New pictures in both folders: ownbush.ozt, ownblade.ozt, ownvine.ozt, ownfern.ozt.
"""
import os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
sys.path[1:1] = [here, os.path.dirname(here), os.path.join(os.path.dirname(here), 'viss')]
import bmd, krumi, mufiles, paparde
MAPS = {'06-Arena': (('Object32', 'Object33', 'Object34', 'Object35'), ('Object36', 'Object37')), '08-Tarkan': (('Object16', 'Object17', 'Object18', 'Object19'), ('Object20',))}


if __name__ == '__main__':
    content, out = sys.argv[1:3]
    for where, (bushes, ferns) in MAPS.items():
        place = krumi.MAP = paparde.MAP = os.path.join('map', where, 'objects'); source, folder = (os.path.join(root, place) for root in (content, out)); os.makedirs(folder, exist_ok=True)
        for name, picture in (('ownbush', krumi.bush_picture), ('ownblade', krumi.blade_picture), ('ownvine', krumi.vine_picture), ('ownfern', paparde.picture)): mufiles.write(Image.fromarray(picture(source).round().astype(np.uint8), 'RGBA'), os.path.join(folder, name + '.ozt'))
        for name in bushes: bmd.save(krumi.make(content, name), os.path.join(folder, name + '.bmd'))
        for name in ferns: bmd.save(paparde.make(content, name)[0], os.path.join(folder, name + '.bmd'))
        print(where, *bushes, *ferns)
