# Gold Edition 2.06 aggiornata (r4)

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.6-r4/downloads/Gold-Update-2.06-r4-x64-Setup.exe).

Chiudi il gioco e installa nella cartella Gold Edition esistente, poi riapri il profilo. Versione mostrata: **2.06 r4**. Conserva dati, impostazioni e salvataggi. Backup programma `.before-2.06-r4`; rimuove i precedenti backup eseguibile.

I triangoli di crescita/peggioramento nelle celle normali passano da **11 a 9 pixel di larghezza**, mantenendo la stessa altezza massima di 11 pixel e lo stesso centro. Restano pieni, verdi verso l’alto e rossi verso il basso. Le celle strette mantengono le dimensioni precedenti per lasciare spazio ai numeri. Include tutte le correzioni precedenti.

Un test mirato ASan/UBSan passato (attribute_trends): larghezza, altezza, direzione, numeri liberi e dati inalterati. Eseguibile Windows x64 compilato e file estratti dal setup confrontati con gli input. Nessuna verifica interattiva Windows effettuata.
