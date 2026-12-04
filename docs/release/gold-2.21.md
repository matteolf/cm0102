# Gold 2.21 — titolo 2.10 e avvio storico 1900

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.21/downloads/Gold-Update-2.21-1900-Title-x64-Setup.exe).

Richiede **Gold 2.20**. Chiudi il gioco e installa nella stessa cartella.
Il programma precedente viene conservato in `.before-2.21`.

- Ripristinato esattamente il codice dei widget di `display.c` dal tag
  **v2.0.10**: eliminata la sostituzione del carattere e del colore della 2.19.
- Corretto il filtro di visibilità che iniziava dal 1901. Ora una partita
  nel **1900** esclude dai profili, dalle ricerche e dalla selezione anche
  i giocatori futuri svincolati, come Bellani nato nel 1982. Sono riconosciute
  le nascite dal 1800; rimane la soglia del dodicesimo compleanno.
- Corretto `ita_super.cpp 212`: prima dell’epoca del database può mancare
  legittimamente un vincitore precedente della coppa nazionale. Mantiene
  gli eventuali qualificati documentati e completa i soli posti mancanti
  con club distinti del campionato principale, ordinati per piazzamento
  quando disponibile. Non aggiunge risultati inventati all’albo d’oro.
  La stessa protezione vale per la Supercoppa spagnola. Non cambia il percorso
  originale quando i qualificati esistono né le partenze dal 2001 in avanti.

Sono conservate **tutte le modifiche della 2.20**, incluse carriere, maturazione
Leggende e 1.000 nuove identità (704 indicate come attive nel 1900).
Questi dati non vengono rigenerati né duplicati nella 2.21.
Le fonti revisionate e le identità sono in `packaging/early-football-1000`.
Fra i profili della 2.20 è presente James Richardson Spensley:
[biografia](https://en.wikipedia.org/wiki/James_Richardson_Spensley).
La copertura mondiale resta incompleta; i 944 club iniziali irrisolti della
2.20 rimangono tali, salvo un’associazione già documentata nella cronologia.

Il setup aggiorna solo l’eseguibile: preserva i file dati installati dalla
2.20, i salvataggi, le impostazioni e le correzioni CSV.
Per verificare le rose iniziali corrette occorre una nuova partita.
Il filtro di visibilità vale anche nelle partite caricate, senza cancellare
record o riscrivere i trasferimenti.

Controlli mirati: tre test ASan/UBSan (`historical_super`, `player_visibility`,
`updates_screen`), tutti superati in 0,05 secondi; build Windows x64 e setup
NSIS. Nessuna campagna estesa nel gioco Windows.

Codice originale letto: heading 0x803f30..0x803f79; qualificati Supercoppa
italiana 0x65fa60..0x65fc8e (manca il vincitore a 0x65fb86..0x65fbbb).
I wrapper delle Supercoppe erano già presenti; non si aggiungono nuovi
punti di intercettazione nativi.
