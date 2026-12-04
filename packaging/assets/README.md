# Grafica Gold Edition

Il marchio Gold Edition è condiviso dal sito, dal pacchetto Mac e dalla schermata di avvio. Il file introduttivo usa 520×520 pixel in formato RGB565 e 46 colori, come l'immagine originale su cui si basa l'allocazione del motore.

Per rigenerare la grafica servono Python, Pillow e i caratteri DejaVu Sans e Serif.

```sh
python3 tools/logo/make_gold_logo.py site/assets/gold-edition.png
python3 tools/release/make_intro_logo.py site/assets/gold-edition.png packaging/assets/gold-intro.rgn
```
