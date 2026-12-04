# Gold 2.07 preview 11 — riparazione dei riferimenti contratti

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Chiudere il gioco, installare il setup nella cartella Gold Edition esistente
e avviare **Avvia Gold Edition.lnk**. Caricare la stessa partita `Milan.sav`:
la riparazione avviene in memoria al termine del caricamento. Usare **Salva con
nome** per creare, per esempio, `Milan-riparato.sav`, conservando l'originale.
Non occorre ricominciare la carriera o reimportare il CSV.

La partita fornita conteneva riferimenti ai contratti fuori intervallo o di
altri giocatori. Il codice ricostruisce quelli verificabili dalla banca contratti
e scollega solo i riferimenti non validi rimasti; non elimina giocatori né
contratti, non cambia stipendi, scadenze, club o attributi. Nella partita esaminata:
185 collegamenti ripristinati, 228 riferimenti non validi scollegati, nessun
conflitto di scelta rimasto. Il controllo si ripete prima di aggiornare i contratti
e prima di salvare. Il log riporta i conteggi effettivi quando interviene.

L'errore Database.cpp 13126 è stato riprodotto sulla partita fornita con la
preview 10: un indice danneggiato conduceva a una lettura prima dell'array club.
La preview 11 protegge anche quel percorso, oltre a riparare gli indici.
La riparazione riguarda i riferimenti individuati: non inventa dati per altri
campi ausiliari eventualmente danneggiati.

Include il medesimo database corretto della preview 10 (394.350 profili), il
preparatore e la sincronizzazione che conserva correzioni ed eliminazioni locali.
Il setup non apre o riscrive i file `.sav`; la riparazione diventa persistente
quando l'utente salva nel gioco. Il precedente programma resta nel backup
`.before-2.07-preview11`; vengono conservate le impostazioni personali.

Verifica: cinque gruppi mirati passati con ASan/UBSan sui test C: bounds dei
riferimenti club, ricostruzione proprietario/prestito, scelta univoca, assenza di
candidati, idempotenza, conservazione dei byte, ordine di caricamento e schermata
Aggiornamenti. Riprodotti caricamento, punto dell'errore, avanzamento di un giorno
e salvataggio sulla copia della partita fornita, tramite runtime Linux headless.
Ricaricata con successo anche la copia risalvata: nessun indice invalido
rimasto. Il confronto con un caricamento/salvataggio di controllo senza
riparazione conferma identici tutti i 26.662.370 byte dei giocatori e il
contenuto dei contratti: nessuna variazione aggiuntiva introdotta dalla riparazione.
La prova interattiva Windows non è stata eseguita. Dettagli e risultati nei file
`gold-2.07-preview11-tests.txt`, `gold-2.07-preview11-artifact.json` e
`2026-11-18-saved-contract-indexes.md` nella cartella research.
