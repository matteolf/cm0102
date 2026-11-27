# Database storici — rose annuali dei club, lotto 2

14 nuove identità: cinque Liverpool, sette Manchester United, due Barcellona.
25 candidati con dati verificabili confrontati col catalogo Gold 2.5, il lotto 1
e 205.008 osservazioni di staff dei cinque mondi storici: 11 già presenti saltati.
Le 3.540 righe precedenti restano identiche nel pacchetto: 3.554 totali.
Nessuna rosa viene dichiarata completa. I casi ancora incerti sono in
unresolved-research.json: niente date sintetiche per gli anni/mese senza giorno.
Nomi e sinonimi documentati, date e fonte sono in research.json e players.json.
CA/PA sono stime editoriali, non misure attribuite alle fonti; piedi neutri se ignoti.
L'ultima apparizione in un club non è dichiarata data certa di ritiro.

## Fonti e metodo
Rose annuali Liverpool 1905/06 (LFChistory), Manchester United 1904/05 (11v11),
Barcellona 1899/1900 e 1904/05; biografie incrociate con LFChistory, MUFCinfo,
Everton Heritage, Grecian Archive, Olympedia e Wikipedia; Transfermarkt usato
anche per confrontare i dati. Alf Schofield: MUFCinfo ed Everton Heritage danno
16 luglio 1876, anziché l'anno approssimativo 1873 di altre schede. Harry Griffiths:
LFChistory e biografia concordano sul 1 febbraio 1886; la discrepanza 2 gennaio
in Transfermarkt è registrata. Identità locali già esistenti non vengono riscritte.

Nuove fonti richieste registrate in research-plan.json: Bukimage per i filoni
sul calcio africano, FootballDatabase.eu, FBref e Legends Database. FBref risponde
403 allo strumento: non attribuiamo dati a pagine illeggibili. Legends Database
dichiara copertura dal 1950; resta per i lotti successivi. Pro Football Reference
è escluso perché riguarda football americano, come confermato dall'utente.

## Installazione
Chiudi gioco e preparatore. Avvia Gold-Database-Storici-Lotto-2-x64-Setup.exe
nella cartella Gold 2.5 o 2.5.1. È un aggiornamento dei dati; non cambia il programma.
Contiene anche i profili del lotto 1: puoi installarlo direttamente su Gold 2.5.
Attendi la sincronizzazione. La spunta finale Avvia Gold Edition è selezionata.
Correzioni ed eliminazioni locali restano prioritarie; i .sav non vengono riscritti.
Per vedere i nuovi profili, crea una partita in un anno compatibile con la carriera.
Dopo sincronizzazione riuscita elimina solo le precedenti copie note dei pacchetti
in game/EarlyFootballImports; conserva catalogo utente, CSV personali e salvataggi.
In caso di mancata sincronizzazione ripeti dal preparatore prima della nuova partita.

## Verifiche
CRC pack/catalogo, ID, date, CA/PA signed, attributi e metadati carriera verificati.
Importatore nativo: aggiunge 14 e conserva 3.540 record inizializzati; seconda
sincronizzazione senza riscrittura. Test di ricerca: 4 passati. Setup compilato
ed estratto per confronto dei contenuti. Prova interattiva Windows non eseguita.

```
python tools/historical/build_missing_players.py --research packaging/historical-club-rosters-lot2/research.json --baseline /percorso/players-00066129ef03c516.bin --previous packaging/missing-players-1900-1999/EarlyFootballImports --output packaging/historical-club-rosters-lot2
python tools/historical/verify_missing_bundle.py packaging/historical-club-rosters-lot2 packaging/missing-players-1900-1999/EarlyFootballImports
```

Prossimi passi separati: continuare le rose annuali, quindi squadre delle grandi
coppe per club e in seguito nazionali U15/U16/U17. Nessun giovane moderno è stato
aggiunto soltanto perché compare in una pagina indicata come futura fonte.
