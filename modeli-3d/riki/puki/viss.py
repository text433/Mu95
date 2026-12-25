"""viss.py <Content> <drawings> <out>: everything of the dragon sets, ready for the game: python3 viss.py .../Client/Content <MU-Zvinas> ../../spele/Content/set/puki

The three sets, the weapons, the wings and the trader who sells them, with their pictures as .ozj/.ozt. mulinux/dragon-items.py puts them on the server."""
from komplekti import *
import shutil, tempfile, mufiles, veidi, ieroci, sparni
from lapa import ember


def tone(im):
    """The drawings are nearly black: in the light of the game the steel gets lighter, so that its scales can be seen, and bronze a bit more colour."""
    a = np.asarray(im).astype(float) / 255
    c = a[..., :3]
    high = c.max(-1, keepdims=True)
    grey = 1 - smooth((high - c.min(-1, keepdims=True)) / np.maximum(high, .02), .16, .36)
    c = grey * c ** 1.35 + (1 - grey) * np.clip(c ** 1. * [1.08, 1., .94], 0, 1)
    return Image.fromarray((np.concatenate([c, a[..., 3:]], -1) * 255).round().astype(np.uint8), im.mode)


SKIN = {'level_man01': 'ownadakareivis_N', 'level_man022': 'ownadaburvis_N', 'level_man033': 'ownadaelfa_N'}


def skins(out):
    """Pictures called level... the game swaps for the skin of the hero's class. Those of the first class are drawn for other sets and
    give blue patches here, so the sets bring their skin under a name of their own. _N: the shine of +7 and more leaves it alone."""
    for path in glob.glob(os.path.join(out, '*.bmd')):
        m = bmd.load(path)
        for q in m.meshes:
            q.file = SKIN.get(q.file[:-4].lower(), q.file[:-4]) + q.file[-4:]
        bmd.save(m, path)
    for old, new in SKIN.items():
        os.rename(os.path.join(out, old + '.OZJ'), os.path.join(out, new + '.OZJ'))


def pictured(content, out):
    """In the squares of the inventory the game shows an added piece of armor in the first pose of its own file, and those of the
    game's sets in the first pose of the player, which lies lower. So that both sit alike, the pieces get the player's."""
    player = bmd.load(os.path.join(content, 'player', 'base', 'player.bmd'))
    for path in glob.glob(os.path.join(out, '*01.bmd')):
        if not os.path.basename(path).startswith(('Helm', 'Armor', 'Pant', 'Glove', 'Boot')):
            continue
        m = bmd.load(path)
        named = {b.name: b for b in player.bones if not b.dummy}
        keys = player.actions[0].keys
        for b in m.bones:
            if not b.dummy:                                                     # a skirt has bones of its own: those stay as they are
                b.act = named[b.name].act[:1] if b.name in named else [([b.act[0][0][0]] * keys, [b.act[0][1][0]] * keys)]
        m.actions = player.actions[:1]
        bmd.save(m, path)


def trader(content, out):
    """One model standing in the knight's set: the bones and the calm standing of the player."""
    m = bmd.load(os.path.join(content, 'player', 'base', 'player.bmd'))
    stand = m.actions[1]                                                        # PLAYER_STOP_MALE
    m.actions = [stand] * 3                                                     # stands, looks around, speaks: the game asks for up to three
    for b in m.bones:
        if not b.dummy:
            b.act = [b.act[1]] * 3
    m.meshes = [q for kind in ('Helm', 'Armor', 'Pant', 'Glove', 'Boot') for q in bmd.load(os.path.join(out, kind + 'Puki01.bmd')).meshes]
    for i, q in enumerate(m.meshes):
        q.tex = i
    m.name = 'TraderPuki01'
    bmd.save(m, os.path.join(out, 'TraderPuki01.bmd'))
    print('TraderPuki01', len(m.meshes), sum(len(q.f) for q in m.meshes))


if __name__ == '__main__':
    content, drawings, out = sys.argv[1:4]
    with tempfile.TemporaryDirectory() as tmp:
        s = Stuff(drawings)
        page(s, os.path.join(tmp, 'ownpukis.png'))
        eye(s, os.path.join(tmp, 'ownacs_R.png'))
        ember(os.path.join(tmp, 'ownkvele_R.png'))
        for make in (veidi.knight, veidi.wizard, veidi.elf):
            print(make.__name__, make(content, drawings, tmp).count)
        for make in (ieroci.sword, ieroci.staff, ieroci.shield, ieroci.bow):
            make(content, drawings, tmp)
        for make in (sparni.knight, sparni.wizard, sparni.elf):
            make(content, s, tmp)
        trader(content, tmp)
        pictured(content, tmp)
        skins(tmp)
        shutil.rmtree(out, ignore_errors=True)
        os.makedirs(out)
        for f in sorted(os.listdir(tmp)):
            root, ext = os.path.splitext(f)
            if ext == '.png':
                im = Image.open(os.path.join(tmp, f))
                im = im if '_R' in f else tone(im)
                mufiles.write(im, os.path.join(out, root + ('.ozt' if im.mode == 'RGBA' else '.ozj')))
            else:                                                               # one spelling: the site's file list knows upper from lower case
                shutil.copyfile(os.path.join(tmp, f), os.path.join(out, root + ext.lower()))
    wanted = {q.file.lower().replace('.jpg', '.ozj').replace('.tga', '.ozt') for f in glob.glob(os.path.join(out, '*.bmd')) for q in bmd.load(f).meshes}
    have = {f.lower() for f in os.listdir(out)}
    for f in os.listdir(out):
        if not f.endswith('.bmd') and f.lower() not in wanted:
            os.remove(os.path.join(out, f))
    print('missing', sorted(wanted - have))
