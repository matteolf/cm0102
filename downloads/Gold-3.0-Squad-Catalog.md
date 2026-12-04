# Gold 3.0: riserve, club secondari e valori mancanti

> For a fresh installation or an update, use the [complete Gold Edition 3.1.1 installer](README.md). The material below documents an earlier release.

Chiudi il gioco e avvia **Gold-Update-3.0.0-Reserves-Under-x64-Setup.exe**
selezionando la cartella della Gold Edition completa. Il setup aggiorna il gioco
alla main 221f41ed con queste correzioni e il preparatore offline. Conserva una
copia dell'eseguibile precedente e corregge il catalogo una sola volta.

- Il comando Riserve legge ora il solo byte restituito dalla funzione nativa;
  i byte superiori del registro potevano far fallire la verifica e lasciare
  l'assegnazione Under precedente. Stessa correzione nell'elenco delle squadre.
- Anche 4.975 intervalli delle cronologie di carriera sono ricondotti al club padre,
  conservando date e identità. Il setup corregge il file locale con backup, senza
  sostituire le altre righe o le aggiunte personalizzate.
- Il catalogo distribuito è già corretto. Il setup applica la stessa transazione
  al catalogo locale, conservando identità, attributi e fonti originali. La
  correzione non viene ripetuta caricando una partita. Il collegamento
  **game/Correggi club del catalogo** permette di ripeterla dopo importazioni
  effettuate con preparatori precedenti. Le nuove importazioni la incorporano.
- R, R2, R3 e ogni numero successivo, Reserves/Reserva/Riserve, Primavera,
  U12–U23, Under e Sub vengono ricondotti al club padre della stessa nazione.
  Sono riconosciute le varianti documentate dei nomi e le sigle societarie.
  Le vere squadre B/II restano distinte. Rappresentative senza club padre non
  vengono assegnate arbitrariamente.
- I nuovi ingressi del catalogo corretto usano le Under abilitate del club padre
  compatibili con l'età. Oltre i limiti di età o senza Under attive usano le
  riserve secondo le opzioni esistenti: nessun adulto viene forzato nelle Under.
- Gli zeri sorgente degli attributi tecnici non sono abilità nulle: gli attributi
  mancanti vengono decodificati con la CA sorgente, non quella provvisoria del
  rigeneratore. Se manca anche il valore risolto, la conversione relativa usa
  il valore neutro CA/10 anziché un 1 fisso. Gli zeri dei ruoli rimangono validi.

La correzione del comando Riserve funziona anche nelle carriere esistenti.
La pulizia del catalogo riguarda gli ingressi futuri e le nuove carriere:
**non ristruttura retroattivamente club e giocatori già materializzati nei salvataggi**.
Non corregge automaticamente gli attributi di giocatori già creati.

Verifica sul catalogo distribuito: 395.640 identità conservate, nessuna identità
eliminata, nessun record attributi modificato; 10.586 giocatori reindirizzati da
386 nomi secondari. Le cinque formazioni non accorpate sono Hong Kong Under-16,
HK U23, Team Vaud U21, J-League U22 e ABFF U19. Audit in
[CSV](../docs/research/2026-12-01-catalog-club-audit.csv) e
[riepilogo](../docs/research/2026-12-01-catalog-repair-summary.json).

Controlli mirati: spostamenti con byte superiori del registro non nulli,
prima/riserve/Under e contratti prospetti; suffissi e nomi dei club;
conversione degli attributi mancanti a CA 40 e 180; seconda riparazione senza
alcuna modifica. Compilati gioco e preparatore Windows x64, verificati risorse,
versione e dipendenze del programma e struttura del setup. Installazione e
partita completa su Windows restano da verificare sul PC dell'utente.
