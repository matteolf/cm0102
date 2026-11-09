# Setup completo Gold Edition

Per questa versione usare il **setup completo** pubblicato nelle [release della repository](https://github.com/matteolf/cm0102/releases), dal workflow **Gold Edition complete setup**. [Contenuto e istruzioni](Gold-Edition-Setup.md). Installa anche i file di base; programma, cartella e collegamenti si chiamano Gold Edition. I vecchi update indicati sotto restano archiviati e non comprendono queste ultime correzioni.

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
