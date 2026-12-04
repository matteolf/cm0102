# Diagnostica giocatori e salvataggi — Windows x64

> For a fresh installation or an update, use the [complete Gold Edition 3.1.1 installer](README.md). The material below documents an earlier release.

Chiudi il gioco e avvia `Gold-State-Diagnostic-1.0.0-x64-Setup.exe`. Seleziona la cartella Gold Edition esistente. Il setup aggiorna solo il programma, conservando una copia `.before-state-diagnostic`; non distribuisce database o salvataggi.

Questa versione include la correzione agli ID dell’intake e aggiunge diagnostica. Non dichiara risolti il calo degli attributi e gli errori di salvataggio.

Carica il salvataggio iniziale precedente al calo. Apri il profilo di Shevchenko, prosegui fino al problema, riapri il profilo e prova a salvare con un nome diverso. Quando compare un errore, il testo e la provenienza vengono registrati automaticamente. Invia soltanto il nuovo `Gold-diagnostic.log`, senza il salvataggio.

Il log si trova in `%APPDATA%\cm0102\Gold-diagnostic.log`. Dopo il caricamento deve contenere `build=state-audit-1`.

Registra: fasi giornaliere prima/dopo contratti, competizioni, staff, nazionali, finanze e ritiri; intake; caricamento; salvataggio database e salvataggio completo; apertura profili; tutte le finestre native (testo, chiamante, registri CPU e possibili indirizzi chiamanti nello stack); errori di apertura/scrittura già gestiti dal runtime.

Per ciascuna fase registra un riepilogo dei cambiamenti dei giocatori, ID incoerenti e collegamenti fuori tabella. Mostra i dati completi prima/dopo dei primi 16 giocatori cambiati per fase e segue sempre Shevchenko, Samuel, Delvecchio e Tsigalko, con CA/PA e tutti i 70 byte della riga giocatore. La fase successiva confronta con l’ultima osservazione; un cambiamento rilevato all’ingresso può essere avvenuto nell’intervallo fra le due osservazioni. Non è una traccia di ogni istruzione, di ogni scrittura o di ogni giocatore cambiato.

La diagnostica non esegue funzioni del gioco, non consuma casualità e non modifica memoria, CPU o FPU del gioco. Può aggiungere tempo alle transizioni e aumentare la dimensione del log.

Il log fornito dall’utente arriva al 9 gennaio 2001. L’errore finale in `match_events_free_event_tables` avviene durante la chiusura avviata dall’utente: non è prova di un crash spontaneo durante l’avanzamento. Gli errori `Database.cpp 6390`, `Fine.cpp 291` e `awol.cpp 396` sono stati localizzati nel codice originale, ma il vecchio log non registrava le finestre native per impostazione predefinita. La causa del calo selettivo degli attributi resta da stabilire.

Build: compilare `cm0102_recomp` come Windows x64 usando la toolchain CMake esistente e SDL2 MinGW 2.32.0. Creare il setup con `packaging/windows/state-diagnostic-update.nsi`, passando EXE e OUT_FILE, senza SEASON_ZIP. Checksum in `Gold-State-Diagnostic.sha256`.
