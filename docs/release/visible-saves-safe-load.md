# Salvataggi esterni visibili e intake sospeso al caricamento

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Installer: `downloads/Gold-Visible-Saves-Safe-Load-1.0.0-x64-Setup.exe`. Installare a gioco chiuso nella Gold Edition esistente; backup eseguibile `.before-visible-save-load`. Include gli aggiornamenti precedenti.

## Salvataggio su G:

I percorsi .sav esterni all'installazione venivano scritti nella copia privata `_outside`, mentre Esplora file mostrava il percorso fisico. Per esempio `G:\Il mio Drive\cmgames\milan.sav` poteva corrispondere a `%APPDATA%\cm0102\_outside\G\Il mio Drive\cmgames\milan.sav`.

Ora i .sav esterni vengono letti e scritti nella cartella fisica selezionata, compreso il temporaneo usato dal salvataggio. I file dell'installazione mantengono la protezione precedente. Le copie di sicurezza funzionano anche sui percorsi esterni.

Per recuperare il salvataggio precedente: aprire **Carica partita** e navigare in `G:\Il mio Drive\cmgames`. La scansione recupera le vecchie copie private nella destinazione scelta, conservando gli originali. Se esiste gia un file diverso con lo stesso nome, non viene sovrascritto: la copia recuperata si chiama per esempio `milan-recuperato-1.sav`. In questo caso scegliere quella copia da Carica partita. Una ricevuta privata impedisce di ripubblicare in seguito la vecchia copia sopra una partita aggiornata. L'identita di ogni nome visibile rimane quella del file fisico corrispondente.

Il pulsante Apri cartella e l'indicazione nelle impostazioni usano l'ultima posizione fisica effettivamente aperta o salvata. In caso di errore di recupero, l'originale resta conservato e la scrittura non viene spacciata per riuscita in una cartella diversa. Il recupero richiede che il disco G sia disponibile e scrivibile.

## Intake e caricamento

Il wrapper del caricamento blocca l'intake per l'intera operazione, compresi fallimento e unwind. Al termine ripristina i riferimenti necessari, senza creare giocatori. Tutti i richiami nella stessa data caricata vengono ignorati; l'intake riprende dal successivo avanzamento reale del giorno.

Se si carica il 31 gennaio o il 30 giugno, il primo giorno successivo recupera cumulativamente i blocchi dovuti della finestra precedente. L'ammissibilita viene valutata entro la fine della finestra: non entrano anticipatamente i compleanni del mese successivo. Il ledger continua a impedire duplicati e a conservare gli ingressi gia eseguiti. Il comportamento delle nuove carriere resta quello precedente.

## Verifiche eseguite

- `visible_external_save`: file reali su filesystem locale, cartelle con spazi, recupero, byte originali conservati, conflitto con copia distinta, nessuna ripubblicazione obsoleta, nuovi file visibili, backup esterno e destinazione predefinita invariata. Superato.
- `save_locations` e `save_locations_custom`: superati.
- Quattro casi `historical_intake_load_*`: inizio/fine gennaio e giugno, blocco durante/dopo il caricamento, richiami nello stesso giorno, ripresa e recupero ai confini. Superati.
- Intake runtime, svincolati e finestre giornaliere: superati.
- `historical_load_order` e variante codice stagione disattivo: guardia intorno al loader reale, casi riuscito/fallito/unwind e ordine roster. Superati.
- Compilazione Windows x64 e NSIS completate. Le prove filesystem sono locali Linux e quelle native usano servizi originali simulati; il disco Google Drive dell'utente e una partita completa Windows non sono accessibili in questo ambiente.

La workflow della PR include i nuovi casi e costruisce anche i target aggiunti negli aggiornamenti precedenti.
