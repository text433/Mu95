"""faktura.py <Content> <Grain.inc>: which picture of the maps is of stone, wood, snow or iron (client/src/render/Texture/Grain.inc).

The client puts a fine grain over these pictures (render/Texture/Grain.cpp), so that they stay sharp close to the camera.  A picture that is not in
the lists below gets none: leaves, faces, cloth with patterns, light, water.  o: the folder objects, t: the folder terrain; .ozt: the
picture with holes of that name.
"""
import fnmatch, os, sys

KINDS = ['stone', 'wood', 'wood_across', 'earth', 'snow', 'iron']      # 1 ... 6; wood: the fibres run down the picture
LISTS = {
    'stone': '''00o: angel_stone* c_wall0? bridge_01 copra_gate grave_0? joint ston01 ston02 stone_statue0? tile_01 tile_03 tile_ston01 tile_ston04 tile_ston05 tile_wood01 tile_house01 tombstone* well reagon_*
00t: tileground0? tilerock01
01o: deep_* tilerock01
01t: tilegrass01 tileground0? tilerock0? tilewood01
02o: blockhead fireplace_down.ozt house_stone_* snow_ston sston ti01 ti02 ti05 ti06 titel_* wall_door02 sky
02t: tileground01 tileground03 tilerock02 tilerock03 tilerock04 tilerock06 tilerock07
03t: tilerock01 tilerock03 tilerock04 tilewood01
04o: re_04 re_05 re_07 re_08 t17 t18 t19 taa0?.ozt
04t: tilegrass0? tileground01 tileground03 tilerock0? tilewood01
05o: ston00 ston03 ston033 wood05
05t: tilegrass023 tileground01 tileground011 tileground012 tilerock01 tilerock012 tilerock02 tilerock022 tilerock03 tilerock04 tilewood01
06o: au_02 au_04 au_05 au_07 au_09 au_10 au_11
06t: tilerock0?
07o: ston00 ston033 sea01 wood05
07t: tilegrass02 tileground01 tileground03 tilerock0?
08o: col col2 face face2 finger finger1 gaer gear* hand1 statue statue2 ston ston2 stond test12 test16 test17 test22 test23 test24 test37
08t: tileground0? tilerock0? tilewood01
09o: bacc0?
09t: tilegrass0? tileground0? tilerock0?
11o: br001 bro01 ju01 king01 pant01
11t: tilegrass01 tilegrass02 tileground02 tileground03 tilerock01 tilerock03 tilerock04 tilewood01
17t: tilegrass01 tilegrass02 tileground0? tilerock0? tilewood01''',
    'wood': '''00o: tileground03 bookshelf desk_big chair2.ozt drum tree tree_01 tree_03 tile_windows01 horse_drawn_01 tub tile_wood03 tile_ston06 ship03 streetlight
01o: wood01
02o: bookshelf chair desk_big drums ti03 tree_03 stree bridge01 tile_wood04 wall_door01 wall_door03
02t: tileground02
03o: flower7 ston001 treea00 wood001 wood002 htht01
05o: tileground03 ship03 wood01 wood04
07o: wood01 wood04
08o: casket test18 test2
11o: doorc01 wcd woodc01
11t: tilerock02''',
    'wood_across': '''00o: notice treasure_chest* tile_wood02 tile_ston07.ozt tree_02 ship01
00t: tilewood01
02o: desk drum drum2 snowmachine2 snotice* treasure_chest*
03o: wood01
05o: ship01 wood02 wooda
06o: notice
07o: wood02 wooda''',
    'earth': '''00o: jar_01 tree_04
00t: tilegrass01 tilegrass02 tilerock02
01o: bons
01t: tilegrass02
02o: badge_02.ozt
02t: tilerock05
03o: treea02
03t: tilegrass01 tileground01 tileground03 tilerock02
04o: bons re_02 d_003
05o: wood03
05t: tilegrass01 tilegrass012 tilegrass02
06t: tilegrass01 tilegrass02 tileground03 tilewood01
07o: bons wood03
07t: tilegrass01 tilewood01
08o: sf sf2
08t: tilegrass01 tilegrass02 tilewater01
09t: tilewood01
10t: tilegrass01
11t: tilewater01''',
    'snow': '''02o: ice01 ice_block0? show_ston01
02t: tilegrass01 tilegrass02 tilerock01 tilewood01''',
    'iron': '''00o: fire_light_01.ozt tile_02 steel steel_barred_a.ozt steel_barred_b
01o: wire_netting01
02o: tile_02
17o: so_sc03''',
}


def table(content):
    have = {}
    for name in sorted(os.listdir(os.path.join(content, 'map'))):
        for sub in ('objects', 'terrain'):
            folder = os.path.join(content, 'map', name, sub)
            for f in os.listdir(folder) if os.path.isdir(folder) else ():
                root, ext = os.path.splitext(f.lower())
                if ext in ('.ozj', '.ozt') and not root.endswith(('-hd', '-ui')): have.setdefault(name[:2] + sub[0], []).append(root + ext * (ext == '.ozt'))
    out = {}
    for k, kind in enumerate(KINDS, 1):
        for line in LISTS[kind].splitlines():
            place, names = line.split(': ')
            for pattern in names.split():
                hit = [n for n in fnmatch.filter(have.get(place, []), pattern) if n.endswith('.ozt') == pattern.endswith('.ozt')]
                if not hit: print('no picture', place, pattern)
                for n in hit: out.setdefault(place + '/' + n, k)
    return out


if __name__ == '__main__':
    t = table(sys.argv[1])
    with open(sys.argv[2], 'w') as f:
        f.write('// Made by modeli-3d/riki/viss/faktura.py; sorted by name.\n')
        for name in sorted(t): f.write('{"%s", %d},\n' % (name, t[name]))
    print(len(t), 'pictures')
