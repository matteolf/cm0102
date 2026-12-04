# Aggiornamento del blocco durante Continua

> For a fresh installation or an update, use the [complete Gold Edition 3.1.1 installer](README.md). The material below documents an earlier release.

Questa build include main fino alla PR #37, con Under native, scelta della data,
Azioni giocatore e console diagnostica, più la correzione della scansione dei
ritiri degli slot storici vuoti. Nel codice originale questi slot potevano
entrare nella lista come persone disoccupate; ogni inserimento aumentava il
lavoro della ricerca successiva. Il giorno 250, 8 settembre 2001, è uno dei
quattro giorni in cui il gioco lancia quella scansione e coincide con il punto
del log ricevuto.

La correzione esclude soltanto le identità storiche ancora vuote. Prima di
elaborare i ritiri ripulisce anche le voci corrispondenti già presenti nelle
vecchie liste, mantenendo i ritiri delle persone reali.

Chiudi il gioco, avvia Gold-Retirement-Update.exe e seleziona la cartella della
Gold Edition installata. L'installer aggiorna il programma, conservando il
backup .before-roster-update. Ricarica il salvataggio precedente al blocco e
ripeti Continua. Il log resta in AppData/Roaming/cm0102/Gold-diagnostic.log.

Verifica: 10 test mirati superati, compilazione Windows completata e confronto
con lo scanner originale. Nel test con 12.000 slot, 11.984 ritiri fittizi e oltre
71 milioni di confronti diventano zero; cinque varianti non vuote conservano
memoria, registri e chiamate casuali identiche.

Il salvataggio completo dell'utente non è stato eseguito in questo ambiente.
Resta inoltre da individuare l'origine del nome invalido club cup history.tmp
seguito dal byte 01. Il nome corretto viene ora registrato alla creazione della lista. Se quel solo
terminatore cambia in 01, con oggetto e resto del percorso ancora identici,
viene ripristinato prima dell'apertura. La stessa anomalia è corretta anche se
arriva già dal punto originale che crea questo file interno, identificato nel
codice; altri chiamanti e altri nomi non sono modificati. Altre corruzioni
restano segnalate.
Sono verificati 48 casi del costruttore originale e i controlli sulla correzione.
L'origine della scrittura errata resta da individuare: il log registra le fasi
in cui il danno compare, oltre a chiamante e indirizzo. Le precedenti scritture
fallite della cronologia non vengono ricostruite.

Dettagli: docs/research/2026-11-08-september-retirement-stall.md.

SHA-256: `b94ba0b1f49fc126cb03597bb2a86059d62ed0b3b06e56e38ce4a8f3520941d9`
