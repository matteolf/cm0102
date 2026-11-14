# Gold intro

`gold-intro.rgn` sostituisce i pixel del file legacy `game/Data/bosman_logo.rgn` in entrambi gli installer. Dimensioni 520x520, RGB565, 46 colori come il logo originale: stessa allocazione nativa.

Rigenerazione: `tools/logo/make_bosman_logo.py` sul `logo-original.png` del pacchetto pubblico https://github.com/maxevans60/cm0102-bosman-edition/releases/download/v0.6.1/site-assets.zip, quindi `tools/release/make_intro_logo.py` sul PNG Gold risultante. Il nome del generatore è storico: il testo generato è GOLD EDITION.
