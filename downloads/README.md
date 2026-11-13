Aggiornamento 13 novembre 2026 **06**: [Inserimento giocatori — preferenze incrementali](Gold-Update-2026-11-13-06-Incremental-Intake-1.0.0-x64-Setup.exe). Evita i riordini completi ripetuti durante la creazione della carriera. [Istruzioni e limiti](../docs/release/intake-incremental-06.md).

Aggiornamento precedente 13 novembre 2026 **05**: [Inserimento giocatori più efficiente e contratti squadre B/C](Gold-Update-2026-11-13-05-Intake-Performance-1.0.0-x64-Setup.exe). Installare a gioco e preparatore chiusi nella Gold Edition esistente. [Istruzioni e verifiche](../docs/release/intake-performance-05.md).

Aggiornamento precedente 13 novembre 2026 **04**: [Nuova partita, Inserimento Giocatori e salvataggi nella cartella scelta](Gold-Update-2026-11-13-04-New-Game-Fix-1.0.0-x64-Setup.exe). Installare a gioco e preparatore chiusi nella Gold Edition esistente. [Istruzioni e verifiche](../docs/release/new-game-capacity-04.md).

Aggiornamento precedente 13 novembre 2026 **03**: [Importa giocatori — apertura rapida](Gold-Update-2026-11-13-03-Fast-Player-Launcher-1.0.0-x64-Setup.exe). Include gioco Windows x64 e preparatore con compattazione/pulizia del pacchetto 02. Installare a gioco chiuso nella Gold Edition esistente. [Istruzioni e verifiche](../docs/release/fast-player-launcher-03.md).

Aggiornamento precedente: [Schermate native Under, preparatori e osservatori](Gold-Native-Pages-1.0.0-Setup.exe). Include tutte le correzioni precedenti e lo ZIP 3.9.68. [Istruzioni](Gold-Native-Pages.md).

Aggiornamento precedente: [Giocatori 3.9.68 e attributi migliori](Gold-Players-3968-1.0.0-Setup.exe). Include Debug mode, lo ZIP in `game/Seasons` e le correzioni precedenti. [Istruzioni per importare e aggiornare il vecchio catalogo](Gold-Players-3968.md).

Aggiornamento successivo: [Debug mode — setup di aggiornamento](Gold-Debug-Update-1.0.0-Setup.exe). Aggiunge il controllo immediato della console in Gold Edition Options > Setup, ultima riga. [Istruzioni](Gold-Debug-Update.md). Il pacchetto completo sotto resta la base di installazione; applicare poi questo aggiornamento.

# Setup completo Gold Edition

Per questa versione usare il [pacchetto completo Gold Edition](https://github.com/matteolf/cm0102/archive/bda9d16dcfbe680d902ec874fe3387a6fe3bd201.zip) (circa 406 MB). **Estrarre tutto lo ZIP e avviare Setup.exe**, lasciando accanto la cartella data. Include tutti i file di base e non richiede download durante l'installazione. [Istruzioni e verifiche](Gold-Edition-Setup.md). I vecchi update sotto restano archiviati e non contengono queste ultime correzioni.

Aggiornamento più recente per il blocco durante Continua e il terminatore del file cronologia: [Gold-Retirement-Update.exe](Gold-Retirement-Update.exe). [Istruzioni e limiti verificati](Gold-Retirement-Update.md). Include main fino alla PR #37.

# Aggiornamento Gold Edition per Windows

Chiudere il gioco e avviare Gold-Youth-Update.exe scegliendo la cartella della Gold Edition già installata. Richiede il gioco completo. Sostituisce il programma e conserva il backup .before-youth-update; non sostituisce database o salvataggi. Eseguibile e installer non sono firmati, come richiesto.

Questa build include:
- Slot storici vuoti esclusi dall'inizializzazione delle persone: nel test, zero generazioni di nomi/estrazioni casuali invece di 2/20 per slot.
- Correzione del caso Database.cpp 6424 riprodotto con un collegamento NPC invalido negli slot storici vuoti. Non sopprime gli errori degli altri record; il salvataggio completo dell'utente resta da provare.
- Conversione corretta degli attributi importati dal formato del database a quello interno; i valori mancanti mantengono quelli risolti dalla generazione originale. Confronto con 4.000 casi originali superato. Non dichiara verificati i valori specifici dei giocatori già presenti nel database iniziale.
- Under e assegnazioni preparatori/osservatori accessibili dal menu originale dell'allenatore, dopo Riserve. Aprono le schermate dedicate con widget nativi; non tutte le schermate delle riserve originali sono replicate.
- Ordinamenti per nome, età, ruolo e squadra, in entrambi i versi, più Tutte le squadre.
- Tutti i preparatori assegnabili alle cinque categorie; assegnazione alla squadra salvata e usata nelle partite Under.
- Quarta colonna degli attributi normalmente nascosti e della personalità, configurabile nelle opzioni.
- Pulsanti di preparazione/controllo/impostazioni, cache persistente dei nomi importati e memoria delle scelte compatibili delle leghe. Non tutta la preparazione del mondo è precomputata.
- Precedenti correzioni per rose oltre 50, caricamento dei file, Carriere giocatori e Liste selezionati; Under limitate ai club giocabili, categorie disabilitate protette anche nei percorsi manuali.

Osservatori estesi fino a 124 con assegnazioni indipendenti e salvataggio integrati da main. Il ripristino dei giocatori iniziali conserva ora gli attributi dopo l’inizializzazione originale, senza sovrascriverli con i byte grezzi del database. Il tempo totale di caricamento e i casi specifici dei giocatori segnalati devono essere provati sul database dell'utente.

Dettagli e verifiche: docs/research/2026-11-08-initialization-save-and-native-access.md.

Build 8 novembre 2026. 30 test mirati superati, controlli sul codice originale e compilazione Windows completati. Il gioco completo Windows e il salvataggio dell’utente non sono disponibili in questo ambiente: i tempi effettivi e la partita completa restano da verificare.

SHA-256: `dc33ec581447c97189d38c27026853b77002329b5dfe76e8d092dca57acc54e6`

Aggiornamento review PR #31: tutte e quattro le azioni di importazione sono visibili; la preparazione sostituisce i file cache esistenti tramite host_replace, anche su Windows. Test del menu e ricostruzione/riuso della cache superati; eseguibile Windows ricompilato.
