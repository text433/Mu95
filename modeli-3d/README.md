# MU priekšmetu 3D kopijas

Mu-Linux 0.97k klienta priekšmeti, pārmodelēti no nulles pēc oriģināla izmēriem: tā pati forma, detaļas un krāsas, asākas tekstūras (1024 vai 512 px).

![Salīdzinājums](salidzinajums.png)

- `spelei/` – gatavi `.bmd` un `.OZJ` faili ar tādām pašām mapēm kā klienta `Content/item`. Spēlē vēl nav pārbaudīti.
- `glb/` – tie paši modeļi `.glb` formātā (Blender, Unity, pārlūks).
- `riki/items.py` – paši modeļi, `riki/kit.py` – formas un materiāli.

Pārtaisīt visu (vajag `pip install bpy pillow`, Python 3.13):

    export MU_ITEMS=<Mu-Linux>/client/bin/Client/Content/item
    bash riki/all.sh               # ātrai pārbaudei: all.sh draft
