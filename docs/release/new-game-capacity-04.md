# Aggiornamento 04 — nuova partita e salvataggi

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il log del 13 novembre termina dopo Liste Selezionati, durante l'inserimento dei giocatori. Con 97.706 giocatori la tabella allenamenti ha 586.240 byte: 586.236 byte di righe e quattro di padding. Il controllo precedente rifiutava qualsiasi dimensione non divisibile per sei e provocava `FATAL: cannot reserve the new-game player database` prima dell'espansione a 410.150 giocatori.

Il controllo verifica ora che tutte le righe esistenti siano contenute nel blocco. L'espansione preserva i sei byte di ogni giocatore esistente e inizializza le nuove righe a partire dal conteggio logico, senza interpretare il padding come righe. Le capacità insufficienti o eccessive continuano a essere rifiutate.

La barra originale del caricamento mostra **Inserimento Giocatori** anche nella fase successiva all'inizializzazione originale. Durante l'inserimento si aggiorna ogni 512 record esaminati e arriva al totale; usa il pannello e la gestione eventi originali. Le fasi preliminari di ripristino attributi iniziali e regole stagione sono coperte dalla stessa barra.

Ritirato il vecchio audit degli attributi: nessun controllo nominativo Shevchenko/Samuel/Delvecchio/Tsigalko, snapshot o dump associato nel log. Rimossi anche i messaggi dettagliati di ripristino al caricamento dei salvataggi; la diagnostica essenziale degli errori resta.

## Salvataggi

I percorsi `.sav` esterni usano direttamente il file fisico della cartella scelta dall'utente. Nessun recupero automatico dagli overlay `_outside`, nessun file `-recuperato`, nessuna copia o ricevuta di migrazione. Gli elenchi delle cartelle esterne mostrano i file fisici, senza unire copie private. Se il file scelto non esiste, non viene sostituito con una copia trovata altrove. Le vecchie copie restano dove sono, senza essere modificate o cancellate. Una cartella salvataggi configurata ma non creabile non causa più il reindirizzamento silenzioso dei salvataggi. Restano il normale salvataggio temporaneo e le copie di sicurezza, quando abilitate nelle opzioni.

## Installazione

Chiudere gioco e preparatore. Avviare `Gold-Update-2026-11-13-04-New-Game-Fix-1.0.0-x64-Setup.exe` e scegliere l'installazione Gold Edition esistente. Include il gioco e il preparatore consolidato dell'aggiornamento 02; mantiene l'apertura rapida dell'aggiornamento 03. Esegue backup dei programmi `.before-update-04`; non installa, recupera o sposta file di carriera.

## Verifiche mirate

- `test_training_capacity.c`, ASan/UBSan: riprodotti esattamente 97.706 giocatori, 586.240 byte e richiesta 410.150; crescita a 410.624 righe, contenuto esistente preservato, nuove righe inizializzate, padding senza riallocazione, capacità non valide rifiutate.
- `test_runtime.c`: nuova carriera, barra nativa con testo e completamento, identità/attributi preesistenti preservati, attivazioni al dodicesimo compleanno, caricamento senza catalogo esterno.
- `test_visible_external.c`: percorsi con spazi, vecchio overlay ignorato, nessuna copia di recupero in caso di conflitto, creazione fisica nella cartella scelta, elenco senza file legacy, apertura della cartella effettiva e backup opzionali esistenti.
- Compilazione MinGW Windows x64 e setup NSIS.

La carriera privata completa dell'utente e l'interazione grafica su Windows non sono state eseguite in questo ambiente Linux. Il log dimostra la causa della chiusura segnalata; non dimostra l'assenza di altri problemi successivi.
