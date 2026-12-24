# MU 3D kopijas

Mu-Linux 0.97k spēles modeļi savā formātā: formas, detaļas un krāsas tieši kā oriģinālā, tikai asāki.

- `teksturas/` – visas spēles modeļu tekstūras (priekšmeti, bruņas, spārni, monstri, NPC, efekti, kartes), pārzīmētas līdz 8 reizēm lielākas. Samazinot atpakaļ, sanāk tā pati oriģinālā bilde. Tās uztaisa `.github/workflows/modeli-3d.yml` ar `riki/viss/redraw.py`.
- `spele/` – 6 ar roku no nulles pārmodelēti priekšmeti (Lightning Sword, Larkan Axe, Gorgon Staff, Dragon Slayer Shield, Large Healing Potion, Jewel of Bless) mapēs kā spēles `Content`; zobena zibens ir oriģinālais tīkls ar pārzīmēto tekstūru. Spēlē tie stājas oriģinālu vietā.
- `glb/`, `spelei/`, `salidzinajums.png` – tie paši 6 ar pilna izmēra tekstūrām un salīdzinājums ar oriģināliem.

`mulinux.yml` visu ieliek spēles izlaidumā (`riki/viss/game.py`, spēlē tekstūras ir 256 px, lai pietiek telefona atmiņas).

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
