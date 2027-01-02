#!/usr/bin/env python3
"""The Christmas event on the server: christmas.py <Data> [off]

  monsters of Lorencia drop Gnome Hats; ten of them in the bag become a Sack of Hats
  Santa Claus stands by the tree in Lorencia and changes sacks for presents, as often as one likes
Adds rows and blocks between marks, beside the game's own. Running it again gives
the same files. "off" takes Santa and the hats of the monsters away; the two items
stay known to the server, so that those in the bags do not disappear. Where the
event never was, "off" changes nothing. Prints what it changed.
The models are in modeli-3d/spele, the names of Santa for the client in lang/quests.py.
"""
import os
import re
import sys

MARK = 'mulinux christmas'
SANTA, PLACE = 226, (134, 130, 2)       # a number free in Monster.txt; beside the tree (render/XmasLights.cpp)
HAT, SACK, HATS = 110, 111, 10
CHANCE = 180000                         # of 1000000, for each monster killed in Lorencia


def names(english, latvian, russian):
    return '{ Eng = "%s", Spn = "%s", Por = "%s" }' % (english, latvian, russian)


def lines(english, latvian, russian):
    return '{ Eng = %s, Spn = %s, Por = %s }' % tuple('[%s]' % ', '.join('"%s"' % s for s in x) for x in (english, latvian, russian))


ITEMS = {
    HAT: ('Gnome Hat', names('Gnome Hat', 'Rūķa cepurīte', 'Шапка гнома'),
          lines(['Monsters of Lorencia carry them.', '10 hats become a sack.'],
                ['Krīt no Lorencia monstriem.', '10 cepurītes kļūst par maisu.'],
                ['Падает с монстров Lorencia.', '10 шапок станут мешком.']), 'GnomeHat01'),
    SACK: ('Sack of Gnome Hats', names('Sack of Gnome Hats', 'Cepurīšu maiss', 'Мешок шапок'),
           lines(['Take it to Santa Claus', 'by the tree in Lorencia.'],
                 ['Nes Ziemassvētku vecītim', 'pie eglītes Lorencia.'],
                 ['Отнеси Деду Морозу', 'у ёлки в Lorencia.']), 'HatSack01'),
}
ITEM_BLOCK = '''# %s
[%d]
levels = [
	{ level = 0, name = %s, tooltip = %s },
]
inventory = { position = [0, %s], rotation = [%s], scale = %s }
%s# end of %s'''
# How they lie in the squares of the bag.
POSE = {HAT: ('-0.03', '275, 50, 0', '0.0042'), SACK: ('-0.035', '280, 20, 0', '0.0033')}

NPC = '''[[npc]]
index = %d
name = %s
menu = [
  { name = %s, help = %s },
  { name = %s, help = %s },
]''' % (SANTA, names('Santa Claus', 'Ziemassvētku vecītis', 'Дед Мороз'),
        names('Christmas star', 'Zvaigzne', 'Звезда'),
        lines(['1 Sack of Gnome Hats'], ['1 cepurīšu maiss'], ['1 мешок шапок']),
        names('Jewel of Bless', 'Jewel of Bless', 'Jewel of Bless'),
        lines(['3 Sacks of Gnome Hats'], ['3 cepurīšu maisi'], ['3 мешка шапок']))
RECIPE = '''[[recipe]]
id = %d
npc = %d
menu = %d
name = %s
help = %s
rate = 100
money = 0
ingredients = [
  { item = [14, %d], count = %d },
]
result = { item = [14, %d], level = %d }'''
RECIPES = '\n\n'.join([
    RECIPE % (100, SANTA, 1, names('Star of Christmas', 'Ziemassvētku zvaigzne', 'Звезда Рождества'),
              lines(['Drop it: an item', 'or Zen is inside.'], ['Nomet to zemē:', 'manta vai Zen.'],
                    ['Брось на землю:', 'вещь или Zen.']), SACK, 1, 11, 1),
    RECIPE % (101, SANTA, 2, names('Jewel of Bless', 'Jewel of Bless', 'Jewel of Bless'),
              lines(['For 3 sacks.'], ['Par 3 maisiem.'], ['За 3 мешка.']), SACK, 3, 13, 0)])


class Text:
    """A file of the server, without what an earlier run put in."""

    def __init__(self, data, name):
        self.path = os.path.join(data, name)
        try:
            with open(self.path, encoding='utf-8', errors='surrogateescape', newline='') as f:
                self.old = f.read()
        except FileNotFoundError:
            self.old = ''
        self.end = '\r\n' if '\r\n' in self.old else '\n'
        text = self.old.replace('\r\n', '\n')
        text = re.sub(r'(?m)^# %s\n.*?^# end of %s\n' % (MARK, MARK), '', text, flags=re.S)
        self.lines = [line for line in text.split('\n') if MARK not in line]

    def put(self, at, *new):
        self.lines[at:at] = [line for part in new for line in part.split('\n')]

    def add(self, block):
        if self.lines and self.lines[-1]:
            self.lines.append('')
        self.put(len(self.lines) - 1 if self.lines else 0, '# ' + MARK, block, '# end of ' + MARK)

    def save(self):
        new = self.end.join(self.lines)
        if new != self.old:
            with open(self.path, 'w', encoding='utf-8', errors='surrogateescape', newline='') as f:
                f.write(new)
            print('changed', self.path)


def ends(lines, start=0):
    return next(i for i in range(start, len(lines)) if re.match(r'\s*end\b', lines[i]))


def items(data):
    f = Text(data, 'Item/Item.txt')
    start = next(i for i, line in enumerate(f.lines) if re.fullmatch(r'\s*14\s*', line))
    end = ends(f.lines, start)
    taken = {line.split()[0] for line in f.lines[start + 1:end] if line.split()}
    if taken & {str(number) for number in ITEMS}:
        raise SystemExit('Item.txt: section 14 has other items at our indexes')
    f.put(end, *['\t'.join(map(str, (number, -1, 0, 1, 1, 1, 0, 0, '"%s"' % name, 0, 0, '*', '"Item\\14-potions\\%d\\"' % number, '"%s"' % model))) + '\t// ' + MARK
                 for number, (name, _, _, model) in ITEMS.items()])
    f.save()

    f = Text(data, 'Items/14-potions.toml')
    for number, (_, name, tip, _) in ITEMS.items():
        stack = 'stack = [ { level = 0, max = %d, create = "14,%d" } ]\n' % (HATS, SACK) if number == HAT else ''
        while f.lines and not f.lines[-1]:
            f.lines.pop()
        f.lines += (ITEM_BLOCK % (MARK, number, name, tip, *POSE[number], stack, MARK)).split('\n') + ['']
    f.save()


def event(data, on):
    f = Text(data, 'Monster/Monster.txt')
    if on:
        row = [SANTA, 0, '"Santa Claus"', 2, 50, 0, 15, 30, 70, 20, 10, 30, 0, 0, 0, 5, 400, 1500, 5, 0, 200, 10, 0, 0, 0, 0, 0, 0]
        f.put([i for i, line in enumerate(f.lines) if re.match(r'end\b', line)][-1], '\t'.join(map(str, row)) + '\t// ' + MARK)
    f.save()

    f = Text(data, 'Custom/Encoder/CustomMonster.txt')      # the client takes the model of Santa from here
    if on:
        row = [SANTA, 0, 0, '1.0', r'"Npc\\Santa\\"', '"Santa01"']
        f.put([i for i, line in enumerate(f.lines) if re.match(r'end\b', line)][-1], '\t'.join(map(str, row)) + '\t// ' + MARK)
    f.save()

    f = Text(data, 'Maps/00-Lorencia/Spawns.toml')
    if on:
        start = next(i for i, line in enumerate(f.lines) if re.match(r'npc\s*=\s*\[\s*$', line))
        f.put(start + 1, '  { monster = %d, at = [%d, %d], dir = %d }, # Santa Claus # %s' % (SANTA, *PLACE, MARK))
    f.save()

    path = os.path.join(data, 'Maps/00-Lorencia/Drops.toml')
    f = Text(data, 'Maps/00-Lorencia/Drops.toml')
    drop = '  { item = [14, %d], monster_level = [1, -1], rate = %d }, # Gnome Hat # %s' % (HAT, CHANCE, MARK)
    start = next((i for i, line in enumerate(f.lines) if re.match(r'drop\s*=\s*\[\s*$', line)), None)
    if on and start is not None:
        f.put(start + 1, drop)
    elif on:
        f.add('drop = [\n%s\n]' % drop)
    if any(line.strip() for line in f.lines) or not f.old:
        if f.lines != ['']:
            f.save()
    else:
        os.remove(path)
        print('changed', path)

    for name, block in (('ChaosMix/Npcs.toml', NPC), ('ChaosMix/Recipes.toml', RECIPES)):
        f = Text(data, name)
        if on:
            f.add(block)
        f.save()


if __name__ == '__main__':
    data, on = sys.argv[1], sys.argv[2:] != ['off']
    with open(os.path.join(data, 'Item/Item.txt'), 'rb') as f:
        known = MARK.encode() in f.read()
    if on or known:
        items(data)
        event(data, on)
