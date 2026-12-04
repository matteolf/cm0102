# Gold 2.18 — squadre storiche senza competizioni

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.18/downloads/Gold-Update-2.18-Historical-Clubs-x64-Setup.exe).

Richiede **Gold 2.17**. Chiudi il gioco e installa nella stessa cartella.
Avvia **Avvia Gold Edition.lnk**: nelle impostazioni compare **2.18**.
Non occorre reimportare ZIP o CSV.

Corrette 732 assegnazioni di squadra del lotto 1900–1950. I club già presenti
sono riconosciuti, compreso Racing Club de Paris; quelli mancanti vengono
creati con i rispettivi giocatori, **senza campionati o coppe**.
La rosa continua a rispettare le date dell’intake.

**Per avere le nuove squadre occorre una nuova partita.** Il catalogo locale
viene aggiornato, ma i salvataggi esistenti e i trasferimenti già avvenuti
non vengono riscritti. Correzioni, eliminazioni locali e impostazioni sono
conservate; backup del programma in `.before-2.18`.

Verifiche: tre test mirati ASan/UBSan; fusione reale del catalogo con 732
correzioni limitate ai club, nessuna identità aggiunta o rimossa e nessun
attributo modificato; nuova partita 1900 con intake e 2001 con intake spento
per isolare il caricamento dei club, entrambe fino alla prima notizia.
Tutti i 664 club del registro sopravvivono alla selezione nativa; i nuovi
non hanno competizioni. Build Windows x64, versione PE e contenuto NSIS
controllati. Installazione interattiva Windows non eseguita.

[Elenco, criteri e limiti dei dati](../../packaging/historical-clubs/README.md).
