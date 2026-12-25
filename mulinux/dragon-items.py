#!/usr/bin/env python3
"""The dragon sets on the server: dragon-items.py <Data> [off]

Adds new rows beside the game's own, which stay as they are:
  Item/Item.txt                  three sets, sword, staff, shield, bow, wings (indexes from 100)
  Items/12-wings.toml            what the wings do and their place in the bag
  Monster/Monster.txt            the trader
  Maps/00-Lorencia/Spawns.toml   where the trader stands
  ShopManager.txt, Shop/040 ...  what the trader sells
Running it again gives the same files. "off" takes the trader away; the items
stay known to the server, so that those already bought do not disappear. Where
they never were, "off" changes nothing.
Every row of ours names FOLDER or ends with MARK, which is how it is found.
"""
import os
import re
import sys

FOLDER = 'Set\\puki\\'
MARK = 'Dragon Trader'
# The client knows a trader's number by one byte, and the server sells only in shops below 50.
TRADER, SHOP, PLACE = 225, 40, (131, 131, 3)
SHOP_FILE = 'Shop/%03d - %s.txt' % (SHOP, MARK)

# Section: slot, width, height, piece; then per set (index): level, defense,
# durability, strength, agility. The numbers are those of the set it grew from.
SETS = {
    100: ('Dragonlord', 'Puki', 16, (0, 1, 0, 0)),      # Black Dragon
    101: ('Dragon Mage', 'Burvis', 18, (1, 0, 0, 0)),   # Grand Soul
    102: ('Dragon Huntress', 'Elfa', 19, (0, 0, 1, 0)),  # Divine
}
PIECES = {
    7: ('Helm', 'Helm', 2, 2, {100: (82, 30, 74, 170, 60), 101: (81, 27, 67, 59, 20), 102: (85, 37, 74, 50, 110)}),
    8: ('Armor', 'Armor', 3, 3, {100: (90, 48, 74, 170, 60), 101: (91, 33, 67, 59, 20), 102: (92, 44, 74, 50, 110)}),
    9: ('Pants', 'Pant', 4, 2, {100: (84, 40, 74, 170, 60), 101: (86, 30, 67, 59, 20), 102: (88, 39, 74, 50, 110)}),
    10: ('Gloves', 'Glove', 5, 2, {100: (76, 22, 74, 170, 60), 101: (70, 20, 67, 49, 10), 102: (72, 29, 74, 50, 110)}),
    11: ('Boots', 'Boot', 6, 2, {100: (78, 24, 74, 170, 60), 101: (76, 22, 67, 59, 10), 102: (81, 30, 74, 50, 110)}),
}
# Section: the columns before and after the name, the item it behaves like, its
# model. From Sword of Destruction, Celestial Bow, Dragon Soul Staff, Dragon Shield.
WEAPONS = {
    0: ('0 22 1 4 1 1 0', 'Dragonfang Sword', '82 82 90 35 84 0 0 0 160 60 0 0 1 0 1 0 1', '00,016', 'SwordPuki01'),
    4: ('1 24 2 4 1 1 0', 'Twin Dragon Bow', '92 127 155 35 76 0 0 0 54 198 0 0 2 0 0 1 0', '04,017', 'BowPuki01'),
    5: ('0 0 1 4 1 1 0', 'Dragonfire Staff', '100 46 48 30 0 91 92 0 52 16 0 0 3 1 0 0 1', '05,009', 'StaffPuki01'),
    6: ('1 18 2 2 1 1 0', 'Dragonhead Shield', '60 14 60 60 0 120 40 0 0 4 0 1 0 1', '06,013', 'ShieldPuki01'),
}
# Wings: name, width, height, defense, classes, the item they behave like, model, how far
# down and how large they are in the squares of the bag.
# Their power is that of the game's first wings (level 180, 12% and 2% a level).
WINGS = {
    100: ('Dragonlord Wings', 3, 3, 20, (0, 1, 0, 1), '12,002', 'WingPuki01', -.061, .00125),       # Wings of Satan
    101: ('Dragon Mage Wings', 3, 2, 10, (1, 0, 0, 1), '12,001', 'WingPuki02', -.050, .00105),      # Wings of Heaven
    102: ('Dragon Huntress Wings', 3, 2, 10, (0, 0, 1, 0), '12,000', 'WingPuki03', -.005, .00105),  # Wings of Elf
}
WING_PRICE = 10000000
WING = ('%d = { wing = { defense = 3, inc_damage = [12, 2], dec_damage = [12, 2] }, '
        'inventory = { position = [0, %.3f], rotation = [270, -10, 0], scale = %.5f } } # ' + MARK)
# The light of +7 and more, dim enough to leave each class its colour: red, blue, green.
GLOW = {100: '150\t60\t12', 101: '24\t70\t150', 102: '30\t130\t70'}
# Where each lies in the shop: 8 columns, 15 rows.
SHELF = [(7, 100, 0, 0), (8, 100, 0, 2), (9, 100, 0, 5), (10, 100, 0, 7), (11, 100, 0, 9), (6, 100, 0, 11),
         (7, 101, 2, 0), (8, 101, 2, 2), (9, 101, 2, 5), (10, 101, 2, 7), (11, 101, 2, 9),
         (7, 102, 4, 0), (8, 102, 4, 2), (9, 102, 4, 5), (10, 102, 4, 7), (11, 102, 4, 9),
         (0, 100, 6, 0), (5, 100, 7, 0), (4, 100, 6, 4),
         (12, 100, 2, 11), (12, 101, 5, 11), (12, 102, 5, 13)]


def rows():
    """{section: its new lines of Item.txt}"""
    out = {}
    for section, (piece, model, slot, height, stats) in PIECES.items():
        out[section] = []
        for index, (name, tag, base, classes) in SETS.items():
            level, defense, durability, strength, agility = stats[index]
            if section == 8 and index == 102:
                height = 2
            out[section].append('\t'.join(map(str, [
                index, slot, 0, 2, height, 1, 1, 0, '"%s %s"' % (name, piece), level, defense, 0, durability,
                0, strength, agility, 0, 0, 4, *classes,
                '%02d,%03d' % (section, base), '"%s"' % FOLDER, '"%s%s01"' % (model, tag), GLOW[index]])))
    for section, (before, name, after, base, model) in WEAPONS.items():
        out[section] = ['\t'.join(['100', *before.split(), '"%s"' % name, *after.split(), base, '"%s"' % FOLDER, '"%s"' % model, GLOW[{4: 102, 5: 101}.get(section, 100)]])]
    out[12] = ['\t'.join(map(str, [index, 7, 0, width, height, 1, 1, 0, '"%s"' % name, 100, defense, 200, 180, 0, 0, 0, WING_PRICE, *classes,
                                   base, '"%s"' % FOLDER, '"%s"' % model, GLOW[index]]))
               for index, (name, width, height, defense, classes, base, model, *_) in WINGS.items()]
    return out


class Text:
    """A file of the server, with its own line ends and any letters it has."""

    def __init__(self, data, name):
        self.path = os.path.join(data, name)
        with open(self.path, 'rb') as f:
            self.old = f.read()
        text = self.old.decode('latin-1')
        self.end = '\r\n' if '\r\n' in text else '\n'
        self.lines = [line for line in text.replace('\r\n', '\n').split('\n') if FOLDER not in line and MARK not in line]

    def save(self):
        new = self.end.join(self.lines).encode('latin-1')
        if new != self.old:
            with open(self.path, 'wb') as f:
                f.write(new)
            print('changed', self.path)


def before_end(lines, start=0):
    """The place of the "end" that closes the block."""
    for i in range(start, len(lines)):
        if re.match(r'\s*end\b', lines[i]):
            return i
    raise SystemExit('No "end" after line %d' % start)


def items(data):
    f = Text(data, 'Item/Item.txt')
    for section, new in rows().items():
        starts = [i for i, line in enumerate(f.lines) if re.fullmatch(r'\s*%d\s*' % section, line)]
        if len(starts) != 1:
            raise SystemExit('Item.txt: section %d was not found' % section)
        end = before_end(f.lines, starts[0])
        taken = {line.split()[0] for line in f.lines[starts[0] + 1:end] if line.split()}
        if taken & {line.split('\t')[0] for line in new}:
            raise SystemExit('Item.txt: section %d has other items at our indexes' % section)
        f.lines[end:end] = new
    f.save()

    f = Text(data, 'Items/12-wings.toml')
    known = {m.group(1) for m in (re.match(r'\s*\[?"?(\d+)"?\s*[]=]', line) for line in f.lines) if m}
    first = next((i for i, line in enumerate(f.lines) if line.startswith('[')), len(f.lines))      # a line below a [table] would be a part of it
    f.lines[first:first] = [WING % (index, *row[-2:]) for index, row in WINGS.items() if str(index) not in known]
    f.save()


def trader(data, on):
    f = Text(data, 'Monster/Monster.txt')
    # A trader like Hanzo: no level or life matters. Then: NPC, not golden, size, model.
    row = [TRADER, 0, '"%s"' % MARK, 20, 1000, 0, 15, 30, 70, 20, 100, 30, 0, 0, 0, 5, 400, 1500, 5, 0, 200, 10, 0, 0, 0, 0, 0, 0,
           0, 0, '1.0', '"%s"' % FOLDER, '"TraderPuki01"']
    if on:
        end = before_end(f.lines)
        f.lines[end:end] = ['\t'.join(map(str, row))]
    f.save()

    f = Text(data, 'Maps/00-Lorencia/Spawns.toml')
    if on:
        start = next(i for i, line in enumerate(f.lines) if re.match(r'npc\s*=\s*\[\s*$', line))
        f.lines.insert(start + 1, '  { monster = %d, at = [%d, %d], dir = %d }, # %s' % (TRADER, *PLACE, MARK))
    f.save()

    f = Text(data, 'ShopManager.txt')
    if on:
        end = before_end(f.lines)
        f.lines[end:end] = ['%d\t\t%d\t\t//%s' % (SHOP, TRADER, MARK)]
    f.save()

    path = os.path.join(data, SHOP_FILE)
    if on:
        # Section, index, level, durability, skill, luck, option, excellent, column, row.
        text = '\n'.join(['//Index\tLevel\tDur\tSkill\tLuck\tOption\tExcOp\tSlotX\tSlotY'] +
                         ['%d %d 0 -1 %s 0 %d %d' % (section, index, '0 1 0' if section == 12 else '1 1 4', x, y) for section, index, x, y in SHELF] + ['end'])
        if not os.path.exists(path) or open(path).read() != text:
            with open(path, 'w', newline='\n') as f:
                f.write(text)
            print('changed', path)
    elif os.path.exists(path):
        os.remove(path)
        print('changed', path)


if __name__ == '__main__':
    data, on = sys.argv[1], sys.argv[2:] != ['off']
    with open(os.path.join(data, 'Item/Item.txt'), 'rb') as f:
        known = FOLDER.encode() in f.read()
    if on or known:
        items(data)
        trader(data, on)
