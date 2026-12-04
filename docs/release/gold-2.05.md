# Gold Edition 2.05

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica aggiornamento Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.5/downloads/Gold-Update-2.05-x64-Setup.exe).

Chiudi il gioco e installa nella cartella Gold Edition 2.0 già esistente. Include 2.01–2.04; usare questo setup al posto di 2.03/2.04. Conserva salvataggi, impostazioni e database personali, crea il backup eseguibile `.before-2.05` e rimuove i backup eseguibile 2.01–2.04.

Corregge entrambi i rilievi della review della PR 62:

- **ID notizia:** la pulizia delle vecchie news passa ora il campo nativo `+0xd6` a `News::mark_item_read`. `+0xda` è lo stato letta, non un ID. Con il codice precedente una notizia non letta passava ID 0, con possibile assert/crash; una già letta passava ID 1, potendo coinvolgere la notizia sbagliata. Verificato nell’eseguibile originale a `0x78726b` e `0x7872a7`.
- **ID giocatore nel recupero:** per tipo 2001 legge lo slot 2 (`+0x0d`), mantenendo lo slot 0 (`+5`) per tipo 2000. Lo slot 0 del recupero contiene la fase di recupero, non il giocatore. Verificati `Injury::post_recovery_news` a `0x630f64`/`0x630f86` e `NewsItem::set_slot` a `0x7857ac`.

Il test usa ID 100/101/102 nel campo nativo separato dallo stato letta 0/1. Modella la ricerca per ID e l’aggiornamento idempotente del flag; verifica che le altre notizie rimangano non lette. Per il recupero copre entrambe le fasi 0/1 con giocatore valido, invisibile e fuori intervallo, così i valori della fase non possono essere confusi con l’identità del giocatore.

Due test mirati ASan/UBSan superati: intake_news e updates_screen. Eseguibile Windows x64 compilato e file estratti dal setup confrontati con gli input. Nessuna sessione interattiva Windows effettuata.
