# Database storici, lotto 1 — 27 novembre 2026

102 nuove identità, confrontate con il catalogo Gold 2.5 (584.374 persone)
e 205.008 osservazioni di staff dei cinque mondi storici. Il pacchetto contiene
3540 profili cumulativi: i 3.438 precedenti restano identici nei file.
Otto nuove identità derivano dalle rose annuali Liverpool 1900/01 e Madrid 1902/03;
le altre dalle rose storiche dei Mondiali e delle Olimpiadi. Nessuna rosa è dichiarata completa.

79 destinazioni risolte in club esistenti; 23 non risolte restano svincolati, senza
inventare squadre o paesi. I casi dubbi sono nei file *held.json e dedup-audit.json.
Nazionalità non dedotta dal luogo di nascita: per esempio Maurice Parry è gallese.
Nomi completi e soprannomi documentati sono usati nel confronto dei duplicati.
CA/PA e attributi sono stime editoriali; i valori non sono attribuiti alle fonti.
I piedi restano neutri se non documentati. Il termine certo di carriera è distinto
dall'ultima presenza documentata; non si forza il ritiro nei salvataggi alternativi.

## Installazione
Chiudi gioco e preparatore. Avvia Gold-Database-Storici-Lotto-1-x64-Setup.exe,
seleziona la cartella Gold 2.5/2.5.1 e attendi la sincronizzazione. Il pacchetto
aggiorna solo i dati, senza sostituire il programma o cambiare la sua versione.
Alla fine è selezionato Avvia Gold Edition. Per verificare gli inserimenti usa una
nuova partita con anno compatibile con la carriera; le normali regole dell'intake
restano attive. Il pacchetto non riscrive direttamente un file .sav.
Se la sincronizzazione fallisce, ripetila dal preparatore prima di creare la partita.
Correzioni ed eliminazioni locali restano prioritarie. Nessuna modifica alla rete.
Solo dopo sincronizzazione riuscita viene eliminata la precedente copia di fabbrica
in game/EarlyFootballImports; cataloghi locali, CSV personali e salvataggi restano intatti.

## Riproduzione
Estrattore: tools/historical/extract_sourced_rosters.py. Le righe fattuali verificate
sono in research.json, con URL, data di consultazione e impronta delle righe fonte.
annual-club-research.json contiene le integrazioni manuali dalle rose di club.
Le risposte complete delle pagine non sono redistribuite.

```
python tools/historical/build_missing_players.py --research packaging/missing-players-1900-1999/research.json --baseline /percorso/players-00066129ef03c516.bin --previous packaging/early-football-1900-1910/EarlyFootballImports --output packaging/missing-players-1900-1999
python tools/historical/verify_missing_bundle.py packaging/missing-players-1900-1999 packaging/early-football-1900-1910/EarlyFootballImports
python -m unittest discover -s tests -p test_sourced_rosters.py -v
```

## Prossimi passi, separati
1. Continuare le rose annuali dei club, andando a ritroso prima del 2000.
2. Usare Coppa dei Campioni/Champions, Coppa delle Coppe, Coppa UEFA e Libertadores
   per scegliere altri club e stagioni: prima ricercare le rose, poi le biografie.
3. Giovani: nazionali U15/U16/U17, a partire da Italia U15 Transfermarkt
   https://www.transfermarkt.it/italien-u15/startseite/verein/28461 e convocazioni FIGC.
La pagina U15 attualmente richiede verifica JavaScript allo strumento di ricerca;
non è stata usata per inventare o inserire giocatori. Alcune rose Transfermarkt del
1900 sono vuote: per Milan 1900/01 si usa l'archivio ufficiale del club.
