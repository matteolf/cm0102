# Aggiornamento 03 — apertura rapida Importa giocatori

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il log del 13 novembre mostrava una verifica CRC di 395.477 persone e 4.630.751 record sorgente dopo il clic: la schermata chiamava `player_import_history` in modo sincrono. La stessa lettura veniva ripetuta al ritorno dal preparatore.

Ora il pulsante apre subito il preparatore esterno su un worker. La schermata interna non legge cataloghi, non ricarica dati alla chiusura e non offre più le vecchie operazioni ZIP/CSV/preflight. Tutte le operazioni sono nel preparatore, inclusi compattazione, pulizia e correzioni CSV dell'aggiornamento 02. Durante la preparazione la schermata resta reattiva; il ritorno al menu è disponibile quando il processo esterno termina per evitare l'avvio di una carriera mentre i dati cambiano. Dopo una preparazione riuscita viene richiesto il riavvio per usare i dati aggiornati.

## Installazione

Chiudere gioco e preparatore. Eseguire `Gold-Update-2026-11-13-03-Fast-Player-Launcher-1.0.0-x64-Setup.exe` e selezionare l'installazione Gold Edition esistente. Il setup include gioco Windows x64 e preparatore consolidato, salva una copia dei programmi precedenti e non modifica salvataggi o cataloghi. Avviare il gioco e premere Importa giocatori. Per ridurre i vecchi file scegliere Compatta pacchetto giocatori nella finestra esterna.

## Verifica

Test automatico della schermata effettiva con servizi SDL/processo simulati: avvio differito immediato, frame durante l'attesa, successo, annullamento, errore, nuovo tentativo, errore thread, navigazione e blocco durante una carriera. Nessuna importazione interna, lettura della cronologia o ricaricamento del catalogo ammessi. Compilazione Windows x64 e installer NSIS. Interazione reale su Windows e tempi sul catalogo dell'utente non verificati in questo ambiente Linux.
