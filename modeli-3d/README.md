# MU 3D kopijas

Mu-Linux 0.97k spēles modeļi savā formātā: formas, detaļas un krāsas tieši kā oriģinālā, tikai asāki un apaļāki.

- `teksturas/` – visas spēles modeļu tekstūras (priekšmeti, bruņas, spārni, monstri, NPC, efekti, kartes), pārzīmētas līdz 8 reizēm lielākas. Samazinot atpakaļ, sanāk tā pati oriģinālā bilde. Tās uztaisa `.github/workflows/modeli-3d.yml` ar `riki/viss/redraw.py`.
- `spele/` – 6 ar roku no nulles pārmodelēti priekšmeti (Lightning Sword, Larkan Axe, Gorgon Staff, Dragon Slayer Shield, Large Healing Potion, Jewel of Bless) mapēs kā spēles `Content`; zobena zibens ir oriģinālais tīkls ar pārzīmēto tekstūru. Spēlē tie stājas oriģinālu vietā.
- `glb/`, `spelei/`, `salidzinajums.png` – tie paši 6 ar pilna izmēra tekstūrām un salīdzinājums ar oriģināliem.

`mulinux.yml` visu ieliek spēles izlaidumā: `riki/viss/detail.py` priekšmetiem, bruņām, spēlētājam, NPC, monstriem un karšu lietām (mājas, tilti, koki, akmeņi) uztaisa smalkākus modeļus (oriģinālie punkti paliek vietā, garās malas uz apaļām formām sadalītas un izliektas, ap 2 reizes vairāk plakņu), un `riki/viss/game.py` ieliek ar roku taisītos modeļus un tekstūras (spēlē 256 px, lai pietiek telefona atmiņas). Reljefu pēc tekstūras zīmē `mulinux/relief.patch`, tuvināšanu ar diviem pirkstiem vai peles ritenīti dod `mulinux/zoom.patch`. `mulinux/winter.patch` izvēlnē pieliek "Winter in Lorencia" (noklusēti izslēgts): sniegs uz zemes, jumtiem un kokiem, snieg kā Devias; kartes faili nemainās. `mulinux/brightness.patch` paceļ visas 3D bildes gaismu, ja to ieslēdz izvēlnē "Brightness" (noklusēti kā oriģinālā); kartēm, kas jau ir gaišas (Devias, Tarkan, Atlans, Icarus), mazāk, tumšākajai (Lost Tower) vairāk, sk. `brightness` failā `LightingProfiles.cpp`.

## Pūķu komplekti (papildu mantas)

`spele/Content/map/00-Lorencia/objects/Tree01.bmd` – Lorencijas ozols pēc Blendera prototipa: zari, kauli, šūpošanās un tumšie toņi ir oriģinālie, bet lapas ir zīmētas pa vienai (`ownoak.ozt`), starp lielajiem lapu pušķiem ir mazi, stumbrs ir apaļāks un miza smalkāka (`ownbark.ozj`). Uztaisa `python3 riki/koki/ozols.py <Mu-Linux>/client/bin/Client/Content spele/Content`; tāpat var taisīt pārējos kokus.

`spele/Content/set/puki/` – jauni priekšmeti blakus oriģinālajiem: Dragonlord (karavīrs), Dragon Mage (burvis), Dragon Huntress (elfa), Dragonfang Sword, Dragonhead Shield, Dragonfire Staff, Twin Dragon Bow, spārni Dragonlord Wings, Dragon Mage Wings, Dragon Huntress Wings un tirgotājs "Dragon Trader". Katrai klasei ir sava krāsa: karavīrs sarkans ar zeltu, burvis zils ar sudrabu, elfa smaragdzaļa ar zeltu; gludas lielas plāksnes ar metāla malām kā oriģinālajos komplektos. Krāsas maina vienā vietā, `LOOKS` failā `riki/puki/lapa.py`. Pūķa galva un ragi ņemti no `MU-Zvinas` zīmējumiem. Oriģinālie priekšmeti nav mainīti.

Serverim tos pievieno `mulinux/dragon-items.py` (jaunas rindas ar numuriem no 100, tirgotājs Lorencijā 131, 131, veikals 40); noklusēti spēlē to nav, tikai oriģinālās mantas. Tirgotāju ieliek `install.sh dragons on`, noņem `install.sh dragons off`. Jau nopirktās mantas paliek varoņiem.

Failus no jauna uztaisa šādi:

    python3 riki/puki/viss.py <Mu-Linux>/client/bin/Client/Content <MU-Zvinas mape> spele/Content/set/puki

`lapa.py` taisa tekstūru lapu no zīmējumiem, `forma.py` pamatformas, `komplekti.py` un `veidi.py` bruņas, `ieroci.py` ieročus, `sparni.py` spārnus.

Spārni kustas kā spēles pirmie spārni (Wing04–Wing06), bet ar vairāk locītavām, lai lielā virsma nelūzt. Serverī tie ir rindas 100–102 failos `Item/Item.txt` un `Items/12-wings.toml` (spēle pieļauj kopā 7 papildu spārnus): vajag 180. līmeni, spēks kā pirmajiem spārniem, cena 10 000 000 Zen.

## Rīki

    pip install pillow numpy
    # visi modeļi kā .glb (Blender, Unity, pārlūks), ar kauliem un animācijām
    python3 riki/viss/library.py <Mu-Linux>/client/bin/Client/Content . <izvade> item set player skin npc monster effect map
    # pārskata bilde no .glb failiem
    THREE=<npm pakotne three> NAMES=1 node riki/viss/catalog.js <izvade> bilde.png 16 100 item

6 ar roku taisītie priekšmeti (vajag `pip install bpy pillow`, Python 3.13):

    export MU_ITEMS=<Mu-Linux>/client/bin/Client/Content/item
    bash riki/all.sh               # ātrai pārbaudei: all.sh draft

Asināšanai: Real-ESRGAN x4plus (BSD-3) caur ncnn. Oriģinālie modeļi un tekstūras ir no github.com/EmanuelCatania/Mu-Linux; pašu dizains pieder Webzen.
