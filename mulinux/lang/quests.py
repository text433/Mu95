"""The new quests: what to bring, from which monster, for how many points, and the
texts in the three languages (English, Latvian, Russian).

Each one asks for an item of its own: a level of the four evolution quest items
(14,23 to 14,26) that nothing else in the game drops, with a name of its own.
"""

SCROLL, SWORD, TEAR, SHARD = 23, 24, 25, 26
LORENCIA, DEVIAS = 223, 224          # two captains of our own (numbers free in Monster.txt)

# number: (file of the map, place, where it looks, armour set, its level, right hand, names)
GIVERS = {
    LORENCIA: ('00-Lorencia', (138, 124), 2, 1, 9, (0, 16), ('Captain Roland', 'Kapteinis Rolands', 'Капитан Роланд')),
    DEVIAS: ('02-Devias', (208, 40), 2, 9, 9, (0, 13), ('Captain Edric', 'Kapteinis Edriks', 'Капитан Эдрик')),
}

# Others with a name of ours, each with its last thing the names (christmas.py puts them in the world).
OTHERS = {226: (('Santa Claus', 'Ziemassvētku vecītis', 'Дед Мороз'),)}

# quest number, giver, level from, (item, its level), how many, monster class, chance of 10000, points,
# title, name of the item, what the captain says, where the monster is
QUESTS = [
    (10, LORENCIA, 1, (SHARD, 1), 5, 3, 3500, 10,
     ('Spiders at the walls', 'Zirnekļi pie mūriem', 'Пауки у стен'),
     ('Spider Fang', 'Zirnekļa ilknis', 'Клык паука'),
     ('Spiders crawl right up to the city walls. Bring me 5 fangs as proof that there are fewer of them.',
      'Zirnekļi lien līdz pašiem pilsētas mūriem. Atnes 5 ilkņus kā pierādījumu, ka to kļuvis mazāk.',
      'Пауки ползут к самым стенам города. Принеси 5 клыков как знак, что их стало меньше.'),
     ('Spiders live around Lorencia.', 'Zirnekļi dzīvo ap Lorencia.', 'Пауки живут вокруг Lorencia.')),
    (11, LORENCIA, 10, (SWORD, 1), 5, 0, 3500, 10,
     ('Bull Fighter weapons', 'Bull Fighter ieroči', 'Оружие Bull Fighter'),
     ('Bull Fighter Blade', 'Bull Fighter asmens', 'Клинок Bull Fighter'),
     ('Bull Fighters rob travellers on the road. Take 5 blades away from them.',
      'Bull Fighter uz ceļa aplaupa ceļiniekus. Atņem viņiem 5 asmeņus.',
      'Bull Fighter грабят путников на дороге. Отними у них 5 клинков.'),
     ('Bull Fighters stand around Lorencia.', 'Bull Fighter klīst ap Lorencia.', 'Bull Fighter бродят вокруг Lorencia.')),
    (12, LORENCIA, 20, (SCROLL, 1), 5, 6, 3500, 15,
     ('Secrets of the Lich', 'Lich noslēpumi', 'Тайны Lich'),
     ('Lich Spell', 'Lich burvestība', 'Заклинание Lich'),
     ('The Lich is writing down forbidden spells. Bring me 5 of them, and we will burn them.',
      'Lich pieraksta aizliegtas burvestības. Atnes man 5, un mēs tās sadedzināsim.',
      'Lich записывает запретные заклинания. Принеси 5, и мы их сожжём.'),
     ('The Lich is in Lorencia, near 135, 205.', 'Lich ir Lorencia, ap 135, 205.', 'Lich в Lorencia, около 135, 205.')),
    (13, LORENCIA, 30, (SWORD, 2), 6, 14, 3000, 15,
     ('The dead do not sleep', 'Mirušie neguļ', 'Мёртвые не спят'),
     ('Skeleton Sword', 'Skeleta zobens', 'Меч скелета'),
     ('Skeletons have risen from their graves. Take 6 swords away from them.',
      'Skeleti cēlušies no kapiem. Atņem viņiem 6 zobenus.',
      'Скелеты встали из могил. Отними у них 6 мечей.'),
     ('Skeletons are in Lorencia and Dungeon.', 'Skeleti ir Lorencia un Dungeon.', 'Скелеты в Lorencia и Dungeon.')),
    (14, LORENCIA, 45, (SHARD, 2), 7, 11, 3000, 20,
     ('Ghosts of Dungeon', 'Dungeon rēgi', 'Призраки Dungeon'),
     ('Ghost Shard', 'Rēga šķemba', 'Осколок призрака'),
     ('Ghosts stop our scouts in Dungeon. Bring me 7 shards of theirs.',
      'Dungeon rēgi aizkavē mūsu izlūkus. Atnes 7 to šķembas.',
      'Призраки мешают нашим разведчикам в Dungeon. Принеси 7 осколков.'),
     ('Ghosts are in Dungeon.', 'Rēgi (Ghost) ir Dungeon.', 'Призраки (Ghost) в Dungeon.')),
    (15, LORENCIA, 60, (SWORD, 3), 8, 10, 3000, 25,
     ('Dark Knights', 'Tumsas bruņinieki', 'Рыцари тьмы'),
     ('Dark Knight Blade', 'Dark Knight asmens', 'Клинок Dark Knight'),
     ('Dark Knights are gathering deep in Dungeon. Break their force and bring 8 blades.',
      'Dungeon dziļumā pulcējas Dark Knight. Salauz viņu spēku un atnes 8 asmeņus.',
      'В глубине Dungeon собираются Dark Knight. Сломи их силу и принеси 8 клинков.'),
     ('Dark Knights are deep in Dungeon.', 'Dark Knight ir Dungeon dziļumā.', 'Dark Knight в глубине Dungeon.')),
    (16, LORENCIA, 80, (SCROLL, 2), 1, 18, 5000, 30,
     ('Gorgon', 'Gorgon', 'Gorgon'),
     ('Gorgon Seal', 'Gorgon zīmogs', 'Печать Gorgon'),
     ('Gorgon commands all of them. Defeat it and bring me its seal.',
      'Viņus visus vada Gorgon. Sakauj to un atnes man tā zīmogu.',
      'Всеми ими правит Gorgon. Победи его и принеси мне его печать.'),
     ('Gorgon is at the very bottom of Dungeon.', 'Gorgon ir pašā Dungeon dibenā.', 'Gorgon на самом дне Dungeon.')),
    (20, DEVIAS, 25, (SHARD, 3), 5, 19, 3500, 15,
     ('Cold claws', 'Aukstie nagi', 'Холодные когти'),
     ('Yeti Claw', 'Yeti nags', 'Коготь Yeti'),
     ('Yetis come closer to Devias every night. Bring me 5 claws.',
      'Yeti katru nakti pienāk tuvāk Devias. Atnes man 5 nagus.',
      'Yeti каждую ночь подходят ближе к Devias. Принеси мне 5 когтей.'),
     ('Yetis are in the snow around Devias.', 'Yeti ir sniegos ap Devias.', 'Yeti в снегах вокруг Devias.')),
    (21, DEVIAS, 50, (TEAR, 1), 3, 25, 5000, 20,
     ('Tears of the queen', 'Karalienes asaras', 'Слёзы королевы'),
     ('Ice Tear', 'Ledus asara', 'Ледяная слеза'),
     ('While the Ice Queen rules, winter will not end. Bring me 3 of her tears.',
      'Kamēr valda Ice Queen, ziema nebeigsies. Atnes 3 viņas asaras.',
      'Пока правит Ice Queen, зима не кончится. Принеси 3 её слезы.'),
     ('The Ice Queen is in Devias, near 45, 215.', 'Ice Queen ir Devias, ap 45, 215.', 'Ice Queen в Devias, около 45, 215.')),
    (22, DEVIAS, 80, (SCROLL, 3), 6, 34, 3000, 25,
     ('Curse of the tower', 'Torņa lāsts', 'Проклятие башни'),
     ('Cursed Spell', 'Nolādētā burvestība', 'Проклятое заклинание'),
     ('Cursed Wizards in Lost Tower are preparing a curse. Take 6 spells away from them.',
      'Lost Tower burvji Cursed Wizard gatavo lāstu. Atņem viņiem 6 burvestības.',
      'Маги Cursed Wizard в Lost Tower готовят проклятие. Отними 6 заклинаний.'),
     ('Cursed Wizards are in Lost Tower.', 'Cursed Wizard ir Lost Tower.', 'Cursed Wizard в Lost Tower.')),
    (23, DEVIAS, 100, (TEAR, 2), 6, 47, 3000, 30,
     ('Under the water', 'Zem ūdens', 'Под водой'),
     ('Valkyrie Tear', 'Valkyrie asara', 'Слеза Valkyrie'),
     ('Valkyries guard the sunken city. Bring me 6 of their tears.',
      'Valkyrie sargā nogrimušo pilsētu. Atnes 6 viņu asaras.',
      'Valkyrie стерегут затонувший город. Принеси 6 их слёз.'),
     ('Valkyries are in Atlans.', 'Valkyrie ir Atlans.', 'Valkyrie в Atlans.')),
    (24, DEVIAS, 140, (SHARD, 4), 8, 60, 3000, 40,
     ('Wolves of the desert', 'Tuksneša vilki', 'Волки пустыни'),
     ('Bloody Wolf Fang', 'Bloody Wolf ilknis', 'Клык Bloody Wolf'),
     ('Packs of Bloody Wolves hunt in the desert. Bring me 8 fangs.',
      'Tuksnesī medī Bloody Wolf bari. Atnes man 8 ilkņus.',
      'В пустыне охотятся стаи Bloody Wolf. Принеси мне 8 клыков.'),
     ('Bloody Wolves are in Tarkan.', 'Bloody Wolf ir Tarkan.', 'Bloody Wolf в Tarkan.')),
    (25, DEVIAS, 180, (TEAR, 3), 8, 69, 3000, 50,
     ('War in the sky', 'Karš debesīs', 'Война в небе'),
     ('Alquamos Tear', 'Alquamos asara', 'Слеза Alquamos'),
     ('The last battle is in the sky. Bring me 8 tears of Alquamos.',
      'Pēdējā kauja ir debesīs. Atnes 8 Alquamos asaras.',
      'Последний бой в небе. Принеси 8 слёз Alquamos.'),
     ('Alquamos are in Icarus.', 'Alquamos ir Icarus.', 'Alquamos в Icarus.')),
]

# The two quests of the game itself, only their titles.
TITLES = {
    0: ("Find the 'Scroll of Emperor'!", 'Atrodi Imperatora rulli!', 'Найди Свиток Императора!'),
    1: ('Three Treasures of Mu', 'Trīs MU dārgumi', 'Три сокровища MU'),
}

# The rest of the talk is the same for all of them.
WEAK = ('This work is still too dangerous for you. Come back at level {level}.',
        'Šis darbs tev vēl ir par bīstamu. Atnāc, kad būs {level}. līmenis.',
        'Эта работа пока слишком опасна. Приходи на {level} уровне.')
REWARD = (' Reward: {points} points.', ' Balva: {points} punkti.', ' Награда: {points} очков.')
WAITING = ('I am waiting: {item} x {count}. {where} Come back when you have all of it.',
           'Es gaidu: {item} x {count}. {where} Atnāc, kad viss būs savākts.',
           'Я жду: {item} x {count}. {where} Вернись, когда всё соберёшь.')
READY = ('You have brought all of it! Give it to me, and the reward is yours.',
         'Tu visu atnesi! Atdod man, un balva būs tava.',
         'Ты всё принёс! Отдай мне, и награда твоя.')
DONE = ('Thank you! You get {points} points. Talk to me again, there is more work.',
        'Paldies! Tu saņem {points} punktus. Uzrunā mani vēlreiz, darba vēl ir daudz.',
        'Спасибо! Ты получаешь {points} очков. Поговори со мной ещё раз, работа есть.')
LAST = {
    LORENCIA: ('Thank you, hero! Lorencia is safe. Captain Edric in Devias has work for you too.',
               'Paldies, varoni! Lorencia ir drošībā. Darbs tev ir arī kapteinim Edrikam Devias.',
               'Спасибо, герой! Lorencia в безопасности. Для тебя есть работа и у капитана Эдрика в Devias.'),
    DEVIAS: ('Thank you, hero! You have done everything we could ask for.',
             'Paldies, varoni! Tu izdarīji visu, ko mēs varējām lūgt.',
             'Спасибо, герой! Ты сделал всё, о чём мы могли просить.'),
}
ACCEPT = ('I will do it.', 'Es to izdarīšu.', 'Я это сделаю.')
REFUSE = ('Not now.', 'Ne tagad.', 'Не сейчас.')
GO = ('I am on my way.', 'Es jau eju.', 'Уже иду.')
GIVE = ('Here, take it.', 'Lūk, ņem.', 'Вот, возьми.')
CLOSE = ('Goodbye.', 'Uz redzēšanos.', 'До встречи.')
