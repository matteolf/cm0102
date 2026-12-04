# Player import recovery — verifica del 2026-11-11

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Base: `67e95b025f9d2a8903bb86b173d220b82b355157`. Installer di aggiornamento per Windows 10/11 x64: `Gold-Import-Recovery-1.0.0-x64-Setup.exe`.

## Test automatici eseguiti

**9/9 PASS** con:

```sh
cmake --build build-tests --target player_import_screen_test player_import_reload_test save_locations_test options_test zip_picker_test historical_memory_files_test --parallel 2
ctest --test-dir build-tests -R '^(player_import|save_locations|options|zip_picker|historical_memory_files)' --output-on-failure
```

| Test | Risultato |
| --- | --- |
| options | PASS |
| zip_picker | PASS: ZIP/CSV UTF-8, argomenti letterali, annullamento, errori, fallback |
| player_import_native | PASS: API nativa con fixture ZIP originali e ASan/UBSan; gli errori UBSan arrestano il test |
| save_locations | PASS: cartella utente e vecchi salvataggi dell'installazione; byte invariati |
| save_locations_custom | PASS: destinazione personalizzata effettiva, creazione cartella, byte invariati |
| player_import_screen | PASS: menu effettivo, worker differito, polling, errori, pulsanti export/CSV/cartella, reload e blocco con carriera aperta |
| player_import_reload | PASS |
| player_import_reload_code_off | PASS |
| historical_memory_files | PASS: file originali invariati |

Le fixture native coprono ordine delle importazioni, valori migliori, deduplica SHA-256, provenienza e ID delle righe senza identità, nome/nazione/club mancanti, compleanni mancanti, precisione e conflitti delle date, nazionalità discordanti, omonimie, club ambigui, CSV UTF-8/BOM/quote, nomi CP1252 accentati, protezione formule, round-trip, azione skip, chiavi/provenienze/ID falsificati, righe duplicate, file obsoleti, date/mapping/azioni errati, ZIP non leggibili, non riconosciuti, incompleti e con traversal. Un report da 160 esclusioni viene esportato interamente dopo riavvio. Una selezione mista conserva gli ZIP validi. Il fallimento del commit della generazione conserva catalogo e CSV precedenti. Migrazione del formato legacy e recupero dei pack cancellati/corrotti sono inclusi.

## ZIP reale incluso nella distribuzione

Importazione nativa di `downloads/Seasons/3.9.68.zip`, usando le firme di produzione:

- 139.769 record giocatore conservati con provenienza;
- 123.600 identità nel catalogo;
- 88.693 giocatori nel pack utilizzabile;
- 34.907 identità bloccate per revisione;
- 51.076 righe nel CSV, tutte con chiavi uniche, motivo, ID sorgente, ZIP e SHA-256;
- CRC di catalogo v3 e `BOSINPK1`: PASS.

Le righe CSV non equivalgono al numero di identità: più record sorgente possono contribuire alla stessa identità.

## Build e installer

Build con GCC MinGW x86-64 14-posix, Python 3.12, capstone 5.0.6, SDL2 MinGW 2.32.0 statico e NSIS 3. L'installer è prodotto da `packaging/windows/player-import-update.nsi`; include il programma e il supplemento ufficiale 3.9.68 previsto dalla base.

`tools/windows/check_installer.py --version 1.0.0` verifica PE32+ x86-64, versioni fisse/stringa, icona, sole DLL Windows di sistema, nome e contenuto dell'installer. Tutti i controlli sono superati. Il checksum SHA-256 accompagna il download.

Le verifiche della schermata esercitano il codice di produzione con servizi SDL e callback originali simulati; non costituiscono una sessione interattiva su Windows. Il problema del percorso dei salvataggi è stato riprodotto a livello del file layer; non è stato ispezionato il PC dell'utente.

La workflow `Player import recovery Windows x64` ripete i test, compila e pubblica l'artifact `Gold-Import-Recovery-Windows-x64` per la PR. Le istruzioni di installazione e correzione CSV sono in [player-import-recovery.md](../player-import-recovery.md).
