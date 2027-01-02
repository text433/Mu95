#!/usr/bin/env python3
"""Put our pictures and models into an installed web client: stage-ui.py <ui> <web-client>.

<ui> is what ui-art.py made, with modeli-3d/spele added to its game folder. New
files get a line in files.txt (path, size, flag, version), the list from which
the page knows the game's files:
  name-ui.ozj   shown in place of name.ozj (ui.patch)
  own*.ozj/ozt  pictures of our own models (own*-ui: the sharper ones, which follow while the game runs)
  set/puki/     the dragon sets, which dragon-items.py adds to the server
  npc/Santa/    Christmas: Santa, the tree, the hats (christmas.py)
  the rest      replaces the game's file; that one is kept in <web-client>/originals
"""
import hashlib
import os
import re
import shutil
import sys


def version(path):
    with open(path, 'rb') as f:
        return hashlib.sha1(f.read()).hexdigest()[:10]


def main():
    ui, site = sys.argv[1:3]
    game = os.path.join(ui, 'game')
    index = os.path.join(site, 'game', 'files.txt')
    with open(index, encoding='utf-8') as f:
        lines = [line for line in f.read().split('\n') if line]
    # Files of an earlier version go first, in case one is no longer made.
    ours = re.compile(r'(-ui\.oz[jt]|/own[^/]*\.oz[jt])$|^Content/(set/puki|npc/Santa|item/14-potions/11[01])/|/XmasTree', re.I)
    for line in lines:
        path = line.split('\t')[0]
        if ours.search(path) and os.path.exists(os.path.join(site, 'game', path)):
            os.remove(os.path.join(site, 'game', path))
    table = {line.split('\t')[0]: line.split('\t')[1:] for line in lines if not ours.search(line.split('\t')[0])}
    originals = os.path.join(site, 'originals')
    for folder, _, names in os.walk(originals):
        for name in names:
            path = os.path.relpath(os.path.join(folder, name), originals).replace(os.sep, '/')
            target = os.path.join(site, 'game', path)
            shutil.copyfile(os.path.join(folder, name), target)
            table[path] = [str(os.path.getsize(target)), table[path][1], version(target)]
    # "b": downloaded before the login screen, like the picture it replaces.
    # Only the interface: the sharper pictures of models follow while the game runs.
    boot = {path.rsplit('.', 1)[0].lower() for path, row in table.items() if row[1] == 'b' and path.startswith('Content/ui/')}
    boot_models = {os.path.dirname(path) for path, row in table.items() if row[1] == 'b' and path.lower().endswith('.bmd')}
    for folder, _, names in os.walk(game):
        for name in names:
            source = os.path.join(folder, name)
            path = os.path.relpath(source, game).replace(os.sep, '/')
            target = os.path.join(site, 'game', path)
            os.makedirs(os.path.dirname(target), exist_ok=True)
            if path in table:
                keep = os.path.join(originals, path)
                if not os.path.exists(keep):
                    os.makedirs(os.path.dirname(keep), exist_ok=True)
                    shutil.copyfile(target, keep)
                first = table[path][1]
            elif path.rsplit('/', 1)[-1].startswith('own') and '-ui.' not in path:
                first = 'b' if os.path.dirname(path) in boot_models else ''
            else:
                first = 'b' if path.rsplit('-ui.', 1)[0].lower() in boot else ''
            shutil.copyfile(source, target)
            table[path] = [str(os.path.getsize(source)), first, version(source)]
    # Not needed to start, so no longer waited for: sounds ("s", fetched right after the login's files) and the dances.
    for path, row in table.items():
        if row[1] == 'b' and re.search(r'^Content/audio/sound/(?!interface/)', path, re.I):
            row[1] = 's'
        elif path.lower().endswith('/customanim.bmd'):
            row[1] = ''
    lines = sorted(('\t'.join([path, *row]) for path, row in table.items()), key=str.lower)
    with open(index, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')

    # Phone controls. Browsers keep these for a day, so a changed one needs a new address.
    page_path = os.path.join(site, 'main.html')
    with open(page_path, encoding='utf-8', newline='') as f:
        page = f.read()
    for name in sorted(os.listdir(os.path.join(ui, 'touch'))):
        source = os.path.join(ui, 'touch', name)
        shutil.copyfile(source, os.path.join(site, 'touch', name))
        page = re.sub(r'touch/%s(\?v=\w+)?' % re.escape(name), 'touch/%s?v=%s' % (name, version(source)), page)
    with open(page_path, 'w', encoding='utf-8', newline='') as f:
        f.write(page)


if __name__ == '__main__':
    main()
