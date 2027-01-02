#!/usr/bin/env python3
"""Latvian, Russian and the new quests for Mu-Linux.

  lang.py client <Client Content> <output Content>   texts, talks and quests of the browser client
  lang.py server <Data>                              the same for the server's files, changed in place
  lang.py code   <client src>                        assets/text/ClientTextLang.h (kept in lang.patch)
  lang.py web    <output folder>                     lv.json and ru.json of the site
  lang.py release <number> <files>                   the version and lang/news.txt into the page and the site
  lang.py check  <Client Content>                    the rules the texts have to follow

The game knows three languages: English, Spanish (Spn) and Portuguese (Por).
Latvian takes the place of Spanish, and Russian that of Portuguese.
"""
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lang'))
from quests import *  # noqa: E402,F403

SLOTS = ('eng', 'spn', 'por')
KEY = bytes((0xfc, 0xcf, 0xab))
SPEC = re.compile(r'%[-+0-9.]*l*[a-zA-Z%]')
FIRST_TALK = 83        # talks of the new quests; the game uses 0 to 82
TITLE_TALK = 170       # titles of quests, shown by the client for a name "#<number>"


def xor(data):
    return bytes(byte ^ KEY[i % 3] for i, byte in enumerate(data))


def table(name):
    with open(os.path.join(HERE, 'lang', name), encoding='utf-8') as f:
        rows = [line.rstrip('\n').split('|') for line in f if line.strip() and not line.startswith('#')]
    for row in rows:
        if len(row) != 3:
            raise SystemExit('%s: %s' % (name, '|'.join(row)))
    return {row[0]: row for row in rows}


def fixed(text, size):
    data = text.encode()
    if len(data) >= size:
        raise SystemExit('too long (%d of %d bytes): %s' % (len(data), size - 1, text))
    return data.ljust(size, b'\0')


def talk(text, answers):
    """A talk: answers are (text, next talk or -1, what it does: -1 nothing, 1 accept, 2 close, 3 hand in)."""
    pad = [0] * (10 - len(answers))
    data = fixed(text, 300) + struct.pack('<i', len(answers))
    data += struct.pack('<10i', *[a[1] for a in answers], *pad) + struct.pack('<10i', *[a[2] for a in answers], *pad)
    data += b''.join(fixed(a[0], 64) for a in answers)
    return data.ljust(1024, b'\0')


def quest_talks(lang):
    """{number: record} for the new quests, and the numbers each quest uses."""
    talks, used, number = {}, {}, FIRST_TALK
    last = {giver: [q for q in QUESTS if q[1] == giver][-1][0] for giver in LAST}
    for q in QUESTS:
        index, giver, level, _, count, _, _, points, title, item, offer, where = q
        fill = dict(level=level, points=points, item=item[lang], count=count, where=where[lang])
        weak, ask, wait, ready, done = range(number, number + 5)
        number += 5
        talks[weak] = talk(WEAK[lang].format(**fill), [(CLOSE[lang], -1, 2)])
        talks[ask] = talk(offer[lang] + REWARD[lang].format(**fill), [(ACCEPT[lang], wait, 1), (REFUSE[lang], -1, 2)])
        talks[wait] = talk(WAITING[lang].format(**fill), [(GO[lang], -1, 2)])
        talks[ready] = talk(READY[lang].format(**fill), [(GIVE[lang], done, 3)])
        thanks = LAST[giver] if last[giver] == index else DONE
        talks[done] = talk(thanks[lang].format(**fill), [(CLOSE[lang], -1, 2)])
        used[index] = (weak, ask, wait, ready, done)
        talks[TITLE_TALK + len(used) - 1] = talk(title[lang], [])
    for index, title in TITLES.items():
        talks[TITLE_TALK + len(QUESTS) + index] = talk(title[lang], [])
    if number > TITLE_TALK or TITLE_TALK + len(QUESTS) + len(TITLES) > 200:
        raise SystemExit('no room for the talks')
    return talks, used


def read(path):
    with open(path, 'rb') as f:
        return f.read()


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)


def client(content, out):
    text = read(os.path.join(content, 'text/eng/Text.bmd'))
    dialog = read(os.path.join(content, 'text/eng/Dialog.bmd'))
    rows = table('global.txt')
    lines = table('dialog.txt')
    for lang, slot in enumerate(SLOTS):
        if lang:
            data = bytearray(text)
            for key, row in rows.items():
                data[int(key) * 300:int(key) * 300 + 300] = xor(fixed(row[lang], 300))
            write(os.path.join(out, 'text', slot, 'Text.bmd'), data)
        data = bytearray(dialog)
        for key, row in lines.items() if lang else ():
            number, _, answer = key.partition('.')
            at = int(number) * 1024
            record = bytearray(xor(data[at:at + 1024]))
            if answer:
                record[0x180 + 64 * int(answer):0x1c0 + 64 * int(answer)] = fixed(row[lang], 64)
            else:
                record[:300] = fixed(row[lang], 300)
            data[at:at + 1024] = xor(record)
        for number, record in quest_talks(lang)[0].items():
            data[number * 1024:number * 1024 + 1024] = xor(record)
        write(os.path.join(out, 'text', slot, 'Dialog.bmd'), data)

    data = bytearray(read(os.path.join(content, 'quest/quest.bmd')))
    used = quest_talks(0)[1]
    for i, q in enumerate(QUESTS):
        index, giver, level, (item, item_level), count = q[:5]
        weak, ask, wait, ready, done = used[index]
        record = bytearray(584)
        struct.pack_into('<hhB', record, 0, 1, 1, giver)
        record[5:37] = fixed('#%d' % (TITLE_TALK + i), 32)
        struct.pack_into('<10B4h', record, 0x26, 1, 1, 14, item, count, item_level, 1, 1, 1, 1, ask, wait, ready, done)
        struct.pack_into('<4BhhIh', record, 0x148, 1, 0xff, 0xff, 0xff, level, 0, 0, weak)
        data[index * 584:index * 584 + 584] = xor(record)
    for index in TITLES:
        record = bytearray(xor(data[index * 584:index * 584 + 584]))
        record[5:37] = fixed('#%d' % (TITLE_TALK + len(QUESTS) + index), 32)
        data[index * 584:index * 584 + 584] = xor(record)
    write(os.path.join(out, 'quest/quest.bmd'), data)

    # The captains look like players: the armour of a knight and a sword.
    spawn = read(os.path.join(content, 'monster/spawn.toml')).decode()
    for number, (_, _, _, armor, level, right, names) in GIVERS.items():
        if '[spawn.%d]' % number in spawn:
            raise SystemExit('monster %d is taken' % number)
        spawn += '\n[spawn.%d]   # %s\nmodel = 390\nload = "none"\ntalk = true\narmor = %d\narmor_level = %d\nright = [%d, %d]\n' % (
            number, names[0], armor, level, *right)
    write(os.path.join(out, 'monster/spawn.toml'), spawn.encode())


BEGIN, END = '//mulinux quests: made by lang.py, do not edit', '//end of mulinux quests'


def put_before_end(path, lines):
    """Our lines go before the "end" of the file, in place of the ones from an earlier version."""
    with open(path, encoding='utf-8', errors='surrogateescape', newline='') as f:
        text = f.read()
    eol = '\r\n' if '\r\n' in text else '\n'
    text = re.sub(re.escape(BEGIN) + r'.*?' + re.escape(END) + r'\r?\n', '', text, flags=re.S)
    at = [m.start() for m in re.finditer(r'^end\b', text, re.M)][-1]
    text = text[:at] + eol.join([BEGIN, *lines, END, '']) + text[at:]
    save(path, text)


def save(path, text):
    with open(path, 'w', encoding='utf-8', errors='surrogateescape', newline='') as f:
        f.write(text)


def web(out):
    """The texts of the site, by their Spanish text."""
    import json
    rows = table('web.txt')
    for lang, name in ((1, 'lv'), (2, 'ru')):
        text = json.dumps({key: row[lang] for key, row in rows.items()}, ensure_ascii=False, indent=2)
        write(os.path.join(out, name + '.json'), text.encode() + b'\n')


def server(data):
    quest, objective, reward, levels = [], [], [], {}
    for q in QUESTS:
        index, giver, level, (item, item_level), count, monster, chance, points, _, name = q[:10]
        for state in range(4):
            quest.append('\t'.join(map(str, (index, giver, state, '*', '*', level if state != 2 else '*', '*', 1, 1, 1, 1))))
        objective.append('\t'.join(map(str, (0, 1, 14 * 32 + item, count, item_level, 0, 0, 0, 0, '*', monster, chance, index, 1, 1, 1, 1, 1))))
        reward.append('\t'.join(map(str, (0, 1, 200, points, 0, 0, 0, 0, 0, index, 1, 1, 1, 1, 1))))
        levels.setdefault(item, []).append('\t{ level = %d, name = { Eng = "%s", Spn = "%s", Por = "%s" } },' % ((item_level,) + name))
    put_before_end(os.path.join(data, 'Quest/Quest.txt'), quest)
    put_before_end(os.path.join(data, 'Quest/QuestObjective.txt'), objective)
    put_before_end(os.path.join(data, 'Quest/QuestReward.txt'), reward)

    path = os.path.join(data, 'Items/14-potions.toml')
    with open(path, encoding='utf-8', newline='') as f:
        text = f.read()
    text = re.sub(r'# mulinux quests\r?\n.*?# end of mulinux quests\r?\n', '', text, flags=re.S)
    for item, lines in levels.items():
        head = '[%03d]\n' % item
        block = '# mulinux quests\nlevels = [\n%s\n]\n# end of mulinux quests\n' % '\n'.join(sorted(lines))
        if len(re.findall(r'^\[%03d\]\r?\n' % item, text, re.M)) != 1:
            raise SystemExit('Items/14-potions.toml: no [%03d]' % item)
        text = re.sub(r'^\[%03d\]\r?\n' % item, lambda _: head + block, text, flags=re.M)
    save(path, text)

    monster = '%d\t0\t"%s"\t2\t50\t0\t15\t30\t70\t20\t10\t30\t0\t0\t0\t5\t400\t1500\t5\t0\t200\t10' + '\t0' * 6
    put_before_end(os.path.join(data, 'Monster/Monster.txt'), [monster % (number, giver[-1][0]) for number, giver in GIVERS.items()])
    for number, (folder, place, look, *_, names) in GIVERS.items():
        path = os.path.join(data, 'Maps', folder, 'Spawns.toml')
        with open(path, encoding='utf-8', newline='') as f:
            text = re.sub(r'.*# mulinux quests\r?\n', '', f.read())
        line = '  { monster = %d, at = [%d, %d], dir = %d }, # %s # mulinux quests\n' % (number, *place, look, names[0])
        text, found = re.subn(r'^npc = \[\r?\n', lambda m: m[0] + line, text, count=1, flags=re.M)
        if not found:
            raise SystemExit('Maps/%s/Spawns.toml: no list of npc' % folder)
        save(path, text)

    messages = table('message.txt')
    for lang, name in ((1, 'Spn'), (2, 'Por')):
        rows = ['%s\t"%s"' % (key, row[lang]) for key, row in messages.items()]
        save(os.path.join(data, 'Message_%s.txt' % name), '//%s, made by lang.py\n%s\nend\n' % (('Latvian', 'Russian')[lang - 1], '\n'.join(rows)))
        # The client has its own; here there were a few names in Spanish and Portuguese.
        for file in ('Client', 'GlobalText', 'Item', 'Monster', 'Skill', 'Tooltip'):
            path = os.path.join(data, 'Text', name, file + '.txt')
            names = ['%d\t"%s"' % (number, giver[-1][lang]) for number, giver in [*GIVERS.items(), *OTHERS.items()]] if file == 'Monster' else []
            save(path, '\n'.join(['//Not here for %s: the English name, or the text the client has.' % ('Latvian', 'Russian')[lang - 1], *names, 'end', '']))


def literal(text):
    return '"%s"' % text.replace('\\', '\\\\').replace('"', '\\"')


def code(src):
    lines = ['// Latvian and Russian texts of the client. Made by mulinux/lang.py from lang/client.txt and lang/own.txt.',
             '#pragma once', '', 'struct ClientTextRow { int id; const char* latvian; const char* russian; };',
             'static const ClientTextRow kClientTextRows[] = {']
    rows = table('client.txt')
    lines += ['    { %s, %s, %s },' % (key, literal(rows[key][1]), literal(rows[key][2])) for key in sorted(rows, key=int)]
    lines += ['};', '', 'struct OwnTextRow { const char* english; const char* latvian; const char* russian; };',
              'static const OwnTextRow kOwnTextRows[] = {']
    lines += ['    { %s },' % ', '.join(map(literal, row)) for row in table('own.txt').values()]
    with open(os.path.join(src, 'assets/text/ClientTextLang.h'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines + ['};', '']))


def release(number, *paths):
    """%MU_RELEASE% in each file becomes {number, date, news: [[number, date, English, Latvian, Russian], ...]}."""
    import json
    import time
    with open(os.path.join(HERE, 'lang/news.txt'), encoding='utf-8') as f:
        news = [line.rstrip('\n').split('|') for line in f if line.strip() and not line.startswith('#')]
    if any(len(row) != 5 for row in news):
        raise SystemExit('news.txt: five parts in every line')
    news = [[int(row[0]), *row[1:]] for row in news if int(row[0]) <= int(number)]
    text = json.dumps({'number': int(number), 'date': time.strftime('%Y-%m-%d', time.gmtime()), 'news': news}, ensure_ascii=False)
    for path in paths:
        page = read(path).decode()
        if page.count('%MU_RELEASE%') != 1:
            raise SystemExit('%s: no place for the version' % path)
        write(path, page.replace('%MU_RELEASE%', text).encode())


def check(content):
    """Another number or kind of %d, %s... than in English makes the game read outside its data."""
    text = read(os.path.join(content, 'text/eng/Text.bmd'))
    bad = 0
    for key, row in table('global.txt').items():
        english = xor(text[int(key) * 300:int(key) * 300 + 300]).split(b'\0')[0].decode('cp1252')
        for version in row[1:]:
            if SPEC.findall(version) != SPEC.findall(english):
                bad += 1
                print('%s: %r, %r' % (key, english, version))
    for name in ('client.txt', 'message.txt'):
        for key, row in table(name).items():
            if SPEC.findall(row[1]) != SPEC.findall(row[2]):
                bad += 1
                print(name, row)
    if bad:
        raise SystemExit('%d texts to correct' % bad)


if __name__ == '__main__':
    {'client': client, 'server': server, 'code': code, 'check': check, 'web': web, 'release': release}[sys.argv[1]](*sys.argv[2:])
