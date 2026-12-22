#!/usr/bin/env python3
"""Put the dragon interface into an installed web client: stage-ui.py <ui> <web-client>.

<ui> is what ui-art.py made. New pictures get a line in files.txt (path, size,
flag, version), the list from which the page knows the game's files.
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
    # Pictures of an earlier version go first, in case one is no longer made.
    for line in lines:
        path = line.split('\t')[0]
        if re.search(r'-ui\.oz[jt]$', path) and os.path.exists(os.path.join(site, 'game', path)):
            os.remove(os.path.join(site, 'game', path))
    lines = [line for line in lines if not re.search(r'-ui\.oz[jt]\t', line)]
    # "b": downloaded before the login screen, like the picture it replaces.
    boot = {line.split('\t')[0].rsplit('.', 1)[0].lower() for line in lines if line.split('\t')[2] == 'b'}
    for folder, _, names in os.walk(game):
        for name in names:
            source = os.path.join(folder, name)
            path = os.path.relpath(source, game).replace(os.sep, '/')
            target = os.path.join(site, 'game', path)
            os.makedirs(os.path.dirname(target), exist_ok=True)
            shutil.copyfile(source, target)
            first = 'b' if path.rsplit('-ui.', 1)[0].lower() in boot else ''
            lines.append('%s\t%d\t%s\t%s' % (path, os.path.getsize(source), first, version(source)))
    lines.sort(key=str.lower)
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
