# Gold Edition artwork

The website, Mac package and game intro share the Gold Edition artwork. The intro uses 520 × 520 RGB565 pixels and a 46-colour palette to match the original engine's allocation.

To regenerate the files, install Python, Pillow and the DejaVu Sans and Serif fonts.

```sh
python3 tools/logo/make_gold_logo.py site/assets/gold-edition.png
python3 tools/release/make_intro_logo.py site/assets/gold-edition.png packaging/assets/gold-intro.rgn
```
