# Correzione errore di salvataggio importazione

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il precedente pack aveva un limite di 400.000 giocatori disponibili, inferiore ai 2.000.000 di identita ammessi dal catalogo. Superando il primo limite, la scrittura falliva e mostrava il generico messaggio «Impossibile salvare l'importazione». Questo e un difetto riprodotto, non ancora una conferma della causa dell'errore sul PC dell'utente: anche spazio, permessi o file bloccati possono provocarlo.

Il limite del pack e ora condiviso tra scrittore e lettore dell'intake ed e pari a 2.000.000. Riguarda il catalogo delle sorgenti, non il numero di giocatori attivi ammessi in una carriera. Nessuna selezione o troncamento automatico elimina giocatori per rientrare nel limite. Prima di scrivere viene controllata la capacita supportata.

Le operazioni indicano il passaggio fallito (catalogo, pack, indice temporaneo o conferma atomica), il percorso e il codice errno/Windows. Su Windows, gli errori transitori di condivisione/blocco durante la conferma vengono ritentati fino a sei volte, a intervalli di 50 ms. L'indice precedente non viene cancellato per forzare la sostituzione. In caso di errore resta valida la generazione precedente; i salvataggi delle carriere non vengono riscritti.

## Verifiche

- `python3 tests/import/test_import.py`: superato, ASan/UBSan, compresi rollback e protezioni CSV.
- CTest `player_import_capacity`: 400.001 giocatori scritti integralmente, rilettura e CRC verificati; errore indotto sull'indice temporaneo con diagnosi e conservazione della generazione precedente. Superato.
- CTest `historical_intake_free_agents` e `historical_intake_daily_windows`: 2/2 superati.
- Compilazione Windows PE x86-64 e installer NSIS completate. Il ritentativo per lock Windows non e stato riprodotto su un PC Windows reale.

## Installazione

Chiudere il gioco, avviare `Gold-Import-Save-Fix-1.0.0-x64-Setup.exe` e selezionare l'installazione Gold Edition esistente. L'eseguibile precedente viene conservato con suffisso `.before-import-save-fix`. Ripetere la selezione degli ZIP la cui importazione non era stata salvata. Se fallisce ancora, riportare il nuovo messaggio completo: distingue il limite da un problema di scrittura sul PC.
