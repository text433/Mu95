# English texts

The client data (`Data/Local`) comes from SpiderMu and is in Spanish. These scripts write English
`Text.bmd` (interface, 597 strings) and `Dialog.bmd` (quest NPCs) from the Spanish originals:

```
python3 build_text.py   <Client>/Data/Local/Text.bmd   Text.bmd
python3 build_dialog.py <Client>/Data/Local/Dialog.bmd Dialog.bmd
```

Then copy the two files over `MU95/Data/Local/` on the phone (and the PC client, if wanted).
Chat commands (`/party`, `/guild`, `/trade`, `/move`, `/war` ...) are left as they are.
