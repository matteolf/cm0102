# Intake giornaliero a gennaio/giugno e contratti biennali

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

## Comportamento

Dal 1 al 31 gennaio e dal 1 al 30 giugno il catalogo completo viene riesaminato in piccoli gruppi giornalieri. Ogni nuova finestra riparte dall'inizio: non prosegue il cursore del mese precedente. La vecchia chiamata annuale concentrata sul 1 luglio è sostituita da queste finestre.

Il gruppo dipende dalla chiave stabile del giocatore, non dal nome, dall'ID riciclabile del salvataggio o dall'ordine di importazione degli ZIP. I gruppi già scaduti restano ricontrollabili fino all'ultimo giorno: un compleanno, un club prima non mappato o un inserimento fallito non fanno saltare definitivamente il record. Il 31 gennaio e il 30 giugno tutti i gruppi sono dovuti. La soglia minima di dodici anni si valuta alla data effettiva di ingresso, senza anticipare il compleanno.

Il registro del salvataggio conserva le identità già acquisite e impedisce duplicati, anche dopo un caricamento o il riciclo di un ID. Le righe irrisolte non vengono marcate come inserite e vengono ricontrollate nella stessa finestra e nelle finestre successive. Nessuna coda vive soltanto in RAM: la ripresa deriva dalla data del gioco, dalla chiave del catalogo e dal registro già salvato. Un file caricato a metà mese recupera anche i gruppi precedenti; un grande arretrato può quindi rendere più pesante quel primo giorno. I record senza dati/club validi restano irrisolti: non si inventa una destinazione per dichiararli completati.

La preparazione iniziale del mondo di una nuova carriera conserva il recupero iniziale già esistente. La suddivisione riguarda le successive giornate di gioco. I giocatori già presenti mantengono attributi, sviluppo e contratti negoziati: non vengono rigenerati o rinnovati automaticamente.

## Due anni di contratto

Ogni nuovo giocatore ammesso riceve un contratto a termine dalla data effettiva d'ingresso allo stesso giorno/mese di due anni dopo. Per il 29 febbraio si usa il 28 febbraio se necessario. Si aggiorna soltanto il contratto appena creato e la sua data nella nuova riga staff; stipendio e clausole native vengono mantenuti.

Evidenza letta nei corpi C tradotti originali: `STAFF_CONTRACT::days_to_end_date` 0x85fa00 legge la scadenza a +0x2d; `format_end_date_text` 0x85e8f0 distingue le forme speciali e legge la stessa data a 0x85e954. La generazione del contratto 0x85e960, blocco 0x85ed7f..0x85ed95, imposta il tipo 2 per il contratto a termine. La data iniziale è +0x25; la data di contratto nella riga staff è +0x46.

## Verifica limitata

Tre test mirati passati: `historical_intake_daily_windows`, `historical_intake_preserve_live`, `historical_intake_catchup`.

Il primo percorre l'intero gennaio e giugno, verifica i compleanni del 31 gennaio e 30 giugno, ripete la stessa giornata, salva/ricarica a metà gennaio, recupera a giugno un club prima assente e un'identità prima ambigua, controlla che tutte le cinque righe siano acquisite senza duplicati e verifica durata/tipo dei quattro nuovi contratti. I contratti di giugno attraversano il passaggio da un anno bisestile a uno non bisestile.

## Installazione

Chiudere il gioco ed eseguire `Gold-Daily-Intake-1.0.0-x64-Setup.exe`, scegliendo la cartella della Gold Edition completa già installata. L'eseguibile precedente resta con suffisso `.before-daily-intake`. Il nuovo programma mantiene tutte le correzioni CSV, squadre e Under dell'updater precedente. Non modifica direttamente i file delle carriere.

## Aggiornamenti originali di giugno e dicembre

Questa parte è sospesa su richiesta dell'utente, in attesa delle righe di `Gold-diagnostic.log` relative al blocco. Nessuna fase originale di contratti, competizioni, giocatori o ritiri viene spostata su date diverse da questo aggiornamento. Non si dichiara risolto il blocco originale di due ore.
