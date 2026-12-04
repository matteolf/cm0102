# Ridurre lo spazio delle importazioni

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

I due `catalog-*.dat` sono la generazione corrente e quella precedente conservata per sicurezza. Contengono anche tutti i record sorgente, motivi di esclusione, provenienze e correzioni: eliminarli per liberare spazio perderebbe informazioni o la copia di recupero.

## Uso

Installare `Gold-Import-Storage-1.0.0-x64-Setup.exe` a gioco chiuso, selezionando l'installazione Gold Edition esistente. Aprire **Importa giocatori > Riduci spazio** e attendere il riepilogo. L'operazione lavora sui cataloghi, pack e CSV gia presenti, inclusa la generazione precedente. Non carica in memoria l'intero catalogo e non richiede di reimportare gli ZIP. Riportera quanti file sono stati compressi e quanti MiB di spazio su disco sono stati liberati, con valori rilevati prima e dopo, non stimati.

**In Esplora file la colonna Dimensione resta uguale.** Nelle proprieta controllare **Dimensioni su disco**, oppure leggere il risultato nel gioco. Il contenuto logico dei file resta identico: non cambia il formato del catalogo e i CSV rimangono apribili con Excel. Windows legge e decomprime i dati in modo trasparente.

La compressione richiede un volume Windows NTFS compatibile; alcuni file system, formati di volume o attributi del file possono impedirla. In questo caso il riepilogo lo segnala e conserva integralmente i file. Un file gia compresso non viene riscritto inutilmente. Non viene promessa una percentuale: il risparmio dipende dai dati e viene misurato sul PC.

## Implementazione e protezioni

Si usa `FSCTL_SET_COMPRESSION` con formato predefinito del file system. La dimensione allocata e rilevata tramite `GetCompressedFileSizeW` con contatori a 64 bit, anche oltre 4 GiB. Per i nuovi cataloghi, pack e CSV la compressione viene richiesta subito dopo la creazione, prima delle scritture grandi. Un fallimento della compressione facoltativa non fa fallire l'importazione.

Il pulsante opera su un worker, sotto il lock delle importazioni, solo su nomi di generazioni validi e sui CSV/report gestiti dall'importatore. Non cancella file o generazioni, non tocca ZIP originali, database sorgente o salvataggi delle partite, non segue punti di reparse Windows e non richiede il reload del pack. Un precedente avviso di riavvio resta visibile. Il setup conserva l'eseguibile precedente con suffisso `.before-import-storage` e include le correzioni anteriori.

## Verifiche

- `player_import_compact`: superato con servizio di compressione simulato, selezione di entrambe le generazioni/CSV, esclusione di salvataggi/ZIP/file estranei, conteggi oltre 4 GiB, casi non supportati/errori, lock e byte dei file invariati.
- `player_import_screen`: superato, pulsante reale, avvio differito, input bloccato durante il worker, risultato visibile e avviso di riavvio conservato.
- `python3 tests/import/test_import.py`: suite ZIP/CSV ASan/UBSan superata, incluse le protezioni di salvataggio e rollback.
- Compilazione Windows x64 e installer NSIS completate. Questo ambiente Linux non dispone di un volume NTFS Windows: il risparmio fisico e il comportamento del driver NTFS saranno verificabili con il riepilogo sul PC dell'utente.
