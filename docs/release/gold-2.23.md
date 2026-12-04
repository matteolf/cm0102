# Gold 2.23 — valutazioni storiche e infortuni

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Corregge i 338 giocatori del pacchetto Italia–Uruguay 1900–1910 che avevano ricevuto tutti CA 126 e PA 132. Mantiene gli stessi ID, nomi, date, club, personalità e metadati. Le abilità vengono ricostruite in coerenza con la nuova CA e il ruolo; la PA viene assegnata indipendentemente. Il modello di maturazione per età rimane quello del gioco.

La revisione produce 63 coppie CA/PA, CA 94–178 e PA 112–188. Sono stime editoriali: 322 profili dispongono di conteggi documentati di presenze di club o nazionali, gli altri conservano una stima prudente esplicitamente indicata. I conteggi incompleti non sono trattati come presenze zero, quelli di Atilio includono anche gare non di campionato. Quindici giocatori hanno una valutazione editoriale specifica. Non si introduce variabilità casuale né legata all'hash del nome. Fonti e criteri sono in `rating-evidence.json`, `rating-review.json` e `tools/historical/historical_ratings.py`.

Il preparatore ora può correggere un profilo di fabbrica già installato solo se la riga locale intera coincide con la precedente generazione immutabile, e la nuova differisce esclusivamente nei 70 byte del profilo calciatore. Modifiche manuali, migliori profili consolidati, esclusioni e identità diverse restano protetti. Il setup comprende il preparatore aggiornato e la precedente generazione per effettuare il confronto. I salvataggi esistenti non vengono riscritti.

## Infortuni dopo Continua nel 1900

Il codice originale è stato letto direttamente in `original/cm0102.exe`: a `0x62b86e..0x62b8b2` il numero di tentativi giornalieri è `STAFF_N / 150`, minimo 10. A `0x62b8e5..0x62b8ed` le righe senza profilo giocatore fanno ripetere l'estrazione senza consumare il tentativo. Aggiungere centinaia di migliaia di righe vuote storiche aumenta quindi i tentativi destinati ai giocatori reali.

Si sostituisce esclusivamente l'operando di popolazione del prodotto a `0x62b873` (bytes `f7 2d 64 23 ae 00`): in modalità stagionale, il conteggio esclude le righe riservate inutilizzate e i giocatori non ancora visibili secondo la regola dei dodici anni. Allocazioni, `STAFF_N`, intervallo di estrazione casuale, minimo 10, probabilità individuali e durata degli infortuni restano quelli originali. La moltiplicazione firmata e i flag mantengono la semantica originale.

Il log registra la popolazione totale, le righe riservate, i futuri giocatori, i tentativi prima/dopo e il numero di giocatori visibili/svincolati. Questo conteggio aiuta a verificare la segnalazione sugli svincolati, che richiede ancora esempi di nomi per distinguere club mancanti e disponibilità storica legittima. Nessuna squadra viene assegnata arbitrariamente.

## Installazione e limiti

Installare sopra Gold 2.22 con il precedente pacchetto Italia–Uruguay 1900–1910, a gioco chiuso. Il setup aggiorna gioco, preparatore e sole valutazioni del catalogo. Conserva la timeline e le squadre già installate. Iniziare una nuova partita per valutare le nuove abilità dall'inizio; gli infortuni già verificatisi in un salvataggio continuano il loro decorso.

Verifiche limitate a due regressioni mirate (sincronizzazione e protezione delle modifiche locali; popolazione degli infortuni), integrità del pacchetto e compilazione Windows. Nessuna simulazione di carriera eseguita. Il meccanismo errato del budget è riprodotto; non si dichiara ancora verificata nel gioco la normalità del numero finale di infortuni.
