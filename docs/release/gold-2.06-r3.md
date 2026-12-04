# Gold Edition 2.06 aggiornata (r3)

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.6-r3/downloads/Gold-Update-2.06-r3-x64-Setup.exe).

Chiudi il gioco e installa nella cartella Gold Edition esistente, poi riapri il profilo giocatore. Nelle opzioni e nel titolo compare **2.06 r3**. Include tutte le correzioni precedenti; conserva dati, impostazioni e salvataggi. Backup del programma `.before-2.06-r3` e pulizia dei precedenti backup eseguibile 2.01–2.06/r2.

Gli indicatori degli attributi sono ora semplici triangoli pieni, senza gambo o contorno: **verde brillante verso l’alto** per crescita, **rosso verso il basso** per peggioramento. Nelle celle normali misurano 11×11 pixel nativi, rispetto al precedente indicatore alto circa cinque pixel. Nelle celle strette si riduce la larghezza per lasciare liberi i numeri. La forma si adatta anche alle righe basse.

I delta continuano a essere quelli della schermata Allenamento; nessun triangolo per attributi invariati o senza storico. Due test mirati ASan/UBSan passati (attribute_trends, updates_screen): pixel e direzione dei triangoli, assenza di contorno, contrasto su fondo chiaro, spazio dei numeri, dati inalterati. Eseguibile Windows x64 compilato e file estratti dal setup confrontati con gli input. Nessuna sessione interattiva Windows effettuata.
