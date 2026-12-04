# Gold 2.07 preview 10 — database corretto incluso

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Aggiorna una installazione completa Gold Edition 2.0 su Windows x64.
Chiudere il gioco, eseguire il setup e scegliere la cartella Gold già utilizzata.
Avviare «Avvia Gold Edition.lnk». Non occorre reimportare il vecchio CSV.

Il setup include il catalogo corretto e il preparatore aggiornato. Sincronizza
il catalogo personale per identità, indipendentemente dalle chiavi dei CSV.
Le correzioni e le eliminazioni locali accettate prevalgono sul pacchetto.
I profili consolidati conservano gli attributi migliori: gli snapshot storici
delle correzioni non vengono riapplicati sopra attributi successivi.
Se l'installazione usa un altro account amministratore, al primo ingresso
il gioco avvia la sincronizzazione con l'account effettivo in una schermata
reattiva; attendere il completamento e usare Indietro. In caso di errore,
leggere `bundle-update.log` nella cartella dati utente di Gold.

Il pacchetto contiene 394.350 profili disponibili: Lionel Messi è associato
al F.C. Barcelona; Alexandros Papadopoulos all'Ethnikos Asteras. Sono incluse
le 91.290 righe corrette già validate dal preparatore, con i dati ricostruibili
conservati dalle fonti. Le 3.271 righe non ricostruibili non sono state inventate.
Il dato nel catalogo non garantisce l'inserimento immediato in qualsiasi vecchia
carriera: restano i controlli di identità, riferimenti e capacità del salvataggio.

Riparazioni del runtime:

- Evita la ricerca della nazionale con nazione nulla per club senza manager
  umano: percorso dei due errori Database.cpp 13126/human_manager.cpp 2826.
- Esclude il recupero incrementale durante aggiornamenti giornalieri e
  salvataggio; preserva lo stato FPU quando rientra dal polling.
- Durante la distruzione delle tabelle lingua, stacca solo puntatori che non
  possiedono più un blocco heap valido; libera normalmente quelli validi.

Il setup non modifica `.sav`, cartelle dei salvataggi o impostazioni personali.
Il precedente eseguibile è conservato come `.before-2.07-preview10`.
Il catalogo personale viene pubblicato atomicamente e conserva la generazione
precedente per recupero. Gli altri cataloghi obsoleti vengono rimossi dal
normale consolidamento. Il pacchetto distribuito contiene solo i tre file
necessari (`current`, catalogo e pack), senza copie legacy new/base-updates;
le vecchie copie installate del pacchetto sono eliminate dal setup.

Verifica: 9 gruppi mirati passati, con ASan/UBSan sui test C e sulla
suite ZIP/CSV,
priorità delle modifiche locali, rollback e interfaccia asincrona. Verificato
anche l'aggiornamento reale del catalogo precedente (365 nuove identità,
394.350 profili disponibili), oltre alla prima installazione. Risultati in
`gold-2.07-preview10-tests.txt` e `gold-2.07-preview10-artifact.json`.
La partita personale del log e l'interazione Windows non sono state riprodotte:
le protezioni sono coperte da fixture mirate e dall'analisi del PE originale.
