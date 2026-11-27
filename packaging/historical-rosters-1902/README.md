# Rose del 1902 per CM 01/02 Gold Edition

Le nove rose provengono dalle prime due pagine del PDF di Magliarossonera.it.
Il CSV riporta le voci del PDF, la decisione e il club usato nel gioco,
oltre alla scheda di Agar dalla ricerca sul 1900.
Le voci con solo il cognome o con iniziali sono state scartate, così come
quelle senza un anno di nascita accertato.

- Aggiunte cinque identità al catalogo cumulativo del lotto 3. Il 1º luglio 1883
  di Ettore Negretti e il 1º luglio 1874 di Franz Josef Schönbrod sono
  convenzionali. Per Joseph William Agar è stato usato il 1º luglio 1874. Le date di Francesco Angeloni e Jean De Fernex sono documentate.
- Riusate 51 identità Gold senza duplicarle. Per le discrepanze sull'anno di
  nascita, il CSV riporta le fonti biografiche che confermano le date mantenute.
- Aggiunta la Squadra Studenti di Milano al registro dei club storici fuori
  dalle competizioni. Il registro include anche i club già disponibili
  nell'aggiornamento Italia–Uruguay 1900–1910.
- Le assegnazioni valgono per il 1902. Per chi compare in più rose è stato
  scelto un solo club di gioco. Il CSV riporta tutte le osservazioni originali.
  La fonte supplementare sul campionato 1900 colloca Agar nel Genoa
  dal 1899 al 1905.

Chiudi gioco e preparatore, quindi installa nella cartella di Gold 2.5 o 2.5.1.
Crea una nuova partita con anno iniziale 1902. L'installer include i tre lotti
precedenti e usa il preparatore già installato. Copia eventuali tabelle club e
carriere preesistenti in `game/HistoricalResearch/Rose-1902` prima di installare
quelle cumulative. Il motore Gold può completare l'inserimento dei giocatori
all'arrivo nella schermata principale.

## Compilazione

Genera i dati con `python tools/historical/build_rosters_1902.py <cartella>`.
Compila `packaging/windows/historical-rosters-1902.nsi` con NSIS e le definizioni
`ROSTER_DATA`, `GENERATION` (dal manifest), `ICON` e `OUT_FILE`.
