# Gold Edition 2.07 preview 9: Lionel Messi e CSV senza action

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.7-preview9/downloads/Gold-Update-2.07-preview9-Messi-CSV-x64-Setup.exe).

Chiudere gioco e preparatore; installare nella cartella Gold Edition esistente e avviare `Avvia Gold Edition.lnk`. Il setup aggiorna entrambi gli eseguibili, mantiene dati/impostazioni/salvataggi e conserva il programma precedente come `.before-2.07-preview9`. La versione nelle impostazioni e **2.07 preview 9**.

I nuovi CSV di correzione non contengono `action`. Il reimport applica automaticamente dati corretti e proposte complete dei conflitti; i vecchi file con la colonna sono solo compatibilita. Le chiavi e la provenienza rimangono protette. Una data locale che rappresenta la stessa data non e una nuova nascita. Cognomi mancanti o composti solo da punteggiatura, date non valide, club assegnati non identificabili e altri dati insufficienti restano da verificare. Non vengono inventati dati per superare i controlli. Reimportare un CSV completo conferma i valori proposti dalle fonti: non costituisce una verifica anagrafica indipendente di ogni atleta.

La verifica reale dell'intero CSV corretto, su una copia isolata del catalogo corrispondente, ha applicato **91.290 righe: 365 aggiunte, 90.925 aggiornate, 0 eliminate e 0 non valide**. Le altre **3.271 righe** del file originale restano separate per revisione. Il CSV mantiene chiavi, SHA, ZIP, database, ID e valori originali; usa UTF-8 con BOM, `;` e CRLF. Il reimport ripetuto e una operazione nulla. Sono record del catalogo, non altrettanti nuovi giocatori creati nella partita. Il file personale corretto viene consegnato separatamente e non e pubblicato in questa repository.

La reimportazione dei grandi elenchi indicizza una sola volta le nazioni/coppie club-nazione e accoda i nuovi profili, ordinandoli una sola volta alla fine. Non cambia le verifiche di provenienza, collisioni, decisioni precedenti o commit atomico. La normalizzazione termina esplicitamente le stringhe prima dei confronti.

Per **Lionel Messi**, l'alias Leo viene normalizzato mantenendo la chiave storica; il club iniziale e **F.C. Barcelona**, visualizzato con il nome localizzato del club nel gioco. Il catalogo esaminato conteneva sia Leo valido sia Lionel ancora in conflitto di club: ora sono una sola identita, con profilo migliore e PA massima, e il conflitto specificamente corretto non lo esclude piu dal pacchetto. La correzione funziona anche sui pacchetti gia preparati. I club assegnati ma non riconosciuti non trasformano piu silenziosamente un giocatore in svincolato.

Se Messi e gia stato importato erroneamente senza squadra e senza una storia di club, la riparazione sul ciclo principale corregge il nome e usa il normale contratto iniziale biennale del club, senza rigenerarlo. Restano ID, attributi e sviluppo; un impiego diverso o una successiva storia di carriera non vengono annullati. Sul pacchetto reale risultante sono stati verificati Lionel Messi (24 giugno 1987, F.C. Barcelona, Argentina, non svincolato) e Alexandros Papadopoulos (17 gennaio 1985, Ethnikos Asteras, Greece).

Rimangono i limiti dei nomi e posti riservati nelle carriere gia create, il filtro 1980 e l'eta minima giocabile. Il recupero non sposta le tabelle e non sovrascrive altri giocatori. Nessun salvataggio personale e stato aperto o riscritto durante queste verifiche.

Validazione: 11 casi mirati ASan/UBSan, suite ZIP/CSV con formati attuale e precedenti, conferma senza action, persistenza, rollback e alias Messi, prova completa del CSV personale sul catalogo isolato, compilazione Windows x64 e confronto dei due eseguibili estratti dal setup. Nessun test interattivo Windows sul salvataggio personale dell'utente.
