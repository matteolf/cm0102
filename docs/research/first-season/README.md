# Prima stagione di una nuova carriera

Gold legge `game/Seasons/clubs.tsv` quando crea una carriera con le regole stagionali. La tabella collega i club alla prima divisione dell'edizione selezionata. Il gioco verifica l'identità del record e cerca per nome quando il database della carriera usa un ID diverso. Un club assente o rinominato in un database può ancora richiedere un record o un alias dedicato.

| Divisione | Stagioni con elenchi di prima divisione |
| --- | --- |
| Premier League, Bundesliga, Liga | 2001/02–2019/20 e 2022/23–2026/27 |
| Serie A, Ligue 1 | 2001/02–2026/27, incluse le composizioni già registrate prima di questo lavoro |
| Brasileirão Série A | Edizioni 2002–2026, indicizzate dalla stagione europea precedente nel motore. Nel 2005 partecipavano 22 club. |
| Primeira Liga | 2004/05, 2006/07–2013/14, 2018/19–2019/20 e 2022/23–2026/27 |
| Eredivisie | 2003/04, 2004/05, 2006/07, 2018/19–2019/20 e 2022/23–2026/27 |

Le nuove liste europee saltano 2020/21 e 2021/22. Si conservano le composizioni di campionato già registrate, mentre le regole delle coppe per il periodo pandemico seguono la scelta dei formati ordinari del 2019. Gli elenchi disponibili riguardano stagioni documentate. Una partenza futura continua a usare i dati e le regole di proiezione del gioco.

L'archivio [cup-entrants.tsv](cup-entrants.tsv) è un riferimento per verificare le qualificate. Contiene le squadre presenti nei preliminari e/o nella fase principale delle coppe UEFA secondo la copertura delle singole fonti, i partecipanti alle edizioni documentate di Libertadores e Sudamericana, le 27 qualificate CONCACAF 2026 e i 32 partecipanti del Mondiale FIFA 2025. Per il 2026/27 include le tre fasi campionato UEFA e le rispettive fasce. I qualificati che raggiungono la fase principale possono comparire in due righe UEFA, una per fase. L'edizione UEFA usa la stagione di inizio, mentre i tornei di anno solare usano l'anno ufficiale. Il motore delle coppe legge ancora le sue tabelle di accesso e non carica questo archivio.

Le fonti sono riportate per riga. Per gli elenchi di campionato ricavati dai calendari si confronta il numero delle società distinte con la dimensione prevista per la stagione.

## Compilazione dell'aggiornamento

Il pacchetto Windows per Gold 2.6 installa solo `game/Seasons/clubs.tsv` e salva l'eventuale versione precedente in `clubs.tsv.before-first-season-clubs`. Gli aggiornamenti geografici, le coppe e i salvataggi hanno i propri file.

```sh
python3 -I tools/seasons/make_clubs.py --check --out build-win/seasons/clubs.tsv
makensis -DREGION_ID=first-season-clubs '-DREGION_NAME=Campionati storici' \
  "-DCLUBS=$PWD/build-win/seasons/clubs.tsv" \
  "-DOUT_FILE=$PWD/downloads/Gold-Update-2.6-First-Season-Clubs-x64-Setup.exe" \
  packaging/windows/gold-2.6-regional-update.nsi
```
