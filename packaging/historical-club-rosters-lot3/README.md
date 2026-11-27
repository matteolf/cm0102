# Database storici — lotto 3

202 nuove identità, con prime presenze documentate tra il 1900 e il 1946.
Lotto chiuso su richiesta dell'utente prima dell'obiettivo di 500.
207 biografie verificate: 5 identità già presenti escluse nel confronto finale.
Conservati, byte per byte, i 3.554 profili precedenti: totale 3.756.
Confronto con il catalogo Gold 2.5 e 205.008 osservazioni di staff dei mondi storici.
Non è una dichiarazione di completezza delle rose.

## Fonti e dati
Biografie Wikipedia fissate alla revisione, date precise incrociate con il registro
Reep fissato al commit 0ec59faa5d81615b7a8200ae6121023a3bc14ce3.
research.json conserva fonti, ruoli e intervalli dei club; players.json le aggiunte
accettate; unresolved-research.json le schede incomplete o in conflitto.
132 assegnazioni a club riconosciuti. Per 70 club sorgente non risolti con certezza,
il giocatore è svincolato: nessuna squadra o nazione del club viene inventata.
CA e PA sono stime editoriali basate sul ruolo e sulle presenze senior documentate,
non valutazioni numeriche tratte dalle fonti. Piedi neutri quando non verificati.
L'ultima presenza documentata delimita l'ammissione in una nuova partita; non viene
spacciata per ritiro certo né impone il ritiro nella carriera alternativa in corso.
Nessun record precedente viene riscritto per applicare le nuove stime.

## Installazione
Chiudi gioco e preparatore. Esegui Gold-Database-Storici-Lotto-3-x64-Setup.exe
nella cartella di Gold 2.5 o 2.5.1. È un aggiornamento dati cumulativo:
include i lotti precedenti e non sostituisce l'eseguibile del gioco.
Attendi la sincronizzazione. Avvia Gold Edition è selezionato nella pagina finale.
I salvataggi e le correzioni/eliminazioni locali restano prioritari e conservati.
Per vedere le aggiunte crea una partita in un anno compatibile con la carriera.
Dopo sincronizzazione riuscita vengono eliminate solo le vecchie generazioni
note in game/EarlyFootballImports; nessuna pulizia delle cartelle personali.
Se la sincronizzazione fallisce, ripeti Prepara database prima della nuova partita.

## Verifiche
Pack/catalogo: CRC, corrispondenza, ID univoci, date, CA/PA signed 1–200,
attributi 1–20 e metadati carriera. 3.554 profili precedenti identici.
Importatore nativo: 202 aggiunte; seconda sincronizzazione senza riscrittura.
7 test di ricerca passati; verificato anche il blocco dei lotti incompleti quando
è richiesto esplicitamente un conteggio esatto. Setup compilato ed estratto per
confronto dei contenuti. Prova interattiva su Windows non eseguita.
