# Database storici Gold Edition

Pacchetti destinati ai dati del gioco e all'installer, senza programma lettore
separato. Ogni ZIP contiene direttamente `Data/` con le tabelle `.dat` e le
configurazioni `.cfg` della fonte. I RAR sono stati convertiti in ZIP senza
modificare le tabelle. Tattiche, eseguibili e materiali esterni alla cartella del
database non sono duplicati nel pacchetto.

| Archivio | Stagione richiesta | Record persona | Ruoli giocatore | Ruoli staff |
|---|---|---:|---:|---:|
| 1965-66.zip | 1965/66 | 40.953 | 23.853 | 17.160 |
| 1970-71.zip | 1970/71 | 10.416 | 10.416 | 0 |
| 1984-85.zip | 1984/85 | 90.129 | 72.595 | 18.158 |
| 1993-94.zip | 1993/94 | 61.125 | 39.903 | 21.284 |
| 1998-99.zip | 1998/99 | 58.789 | 36.647 | 22.264 |

Una persona può avere entrambi i ruoli: le due colonne non vanno sommate per
contare le identità. Non vengono creati un allenatore e un giocatore distinti
per la stessa riga Staff.

`manifest.json` conserva ZIP sorgente, directory originale, SHA-256 di origine
e dei pacchetti, conteggi e SHA-256 di ogni tabella. Le tabelle ricomposte sono
state rilette dal nuovo ZIP e confrontate byte per byte con quelle della fonte.

## Stato dell'integrazione

Questa cartella conserva gli archivi **sorgente immutabili**, non direttamente
avviabili: per questo il loro manifest mantiene `runtime_enabled: false`.
Gold **2.16** distribuisce le versioni adattate in
[historical-worlds](../historical-worlds/README.md), con chiavi native, staff,
filtri temporali e formati delle competizioni Gold. Gli ID sorgente non sono
riutilizzati come ID del mondo Gold.

Il limite di nascita 1980 è rimosso. I nuovi ingressi rispettano l'ultimo anno
di carriera documentato; in mancanza di un ritiro documentato, l'ultima
osservazione limita le nuove ammissioni e non è dichiarata come ritiro.
Le persone già attive in una partita non sono ritirate forzatamente.

## Fonte Legends, sempre ultima

`legends-source.zip` conserva integralmente le tabelle di `ChampmanLegends.rar`.
E una fonte intake, senza stagione selezionabile. Il codice riconosce la firma
club/staff e prende soltanto gli ID revisionati di `legends-research.json`.
Le nascite artificiali nell'archivio non vengono usate per queste persone.

Sono revisionati 25 candidati: 22 storici con nascita e ultimo anno di carriera,
e 3 moderni con data documentata. Sárosi usa il 16 settembre 1912, confermato
dall'utente dopo il confronto delle fonti discordanti. Nasazzi resta sospeso
per il contrasto marzo/maggio. Le fonti e le decisioni sono registrate per ID.

Legends viene accodato fino al termine dell'importazione di tutti gli altri
ZIP, indipendentemente dall'ordine di selezione. Le identita gia presenti con
stessa nascita/nazionalita non vengono sovrascritte. Gli omonimi documentati di
epoche/nazioni diverse hanno una chiave qualificata, senza cambiare gli ID
precedenti. Il club rimane quello di Legends; gli alias verificati risolvono
nomi equivalenti del database, senza trasformare un club assente in svincolo.
Le persone gia attive in una partita conservano club, contratti e attributi.

Un nuovo ingresso storico non viene creato se l'anno corrente supera l'ultimo
anno di carriera documentato. Non si forza il ritiro di una persona gia attiva
nella carriera alternativa del giocatore. Il vecchio limite del 1980 è sostituito in 2.16 dai controlli temporali descritti sopra.

La copertura completa della fonte e in `legends-research.json`: 140.566 ruoli
giocatore associati a Staff, 22.727 persone senza ruolo giocatore. Il confronto
con tutte le fonti precedenti trova 138.605 corrispondenze candidate per nome e
nazione; altre 5 varianti famose sono documentate come gia presenti. Sono
ancora da verificare 1.931 righe, elencate in `legends-pending.csv` (UTF-8 BOM,
separatore punto e virgola). Questo file e un elenco di ricerca, non un CSV
nativo da reimportare: le date non documentate restano vuote. Gli attributi
orfani di una persona Staff sono elencati separatamente. La fonte completa
resta conservata, senza riempire il CSV operativo di duplicati.

La copertura Legends rimane parziale e verificata: 25 identità revisionate
sono già nel pacchetto 2.15, le restanti 1.931 sono sospese. Le partenze con i
cinque database storici sono integrate dal successivo aggiornamento 2.16;
vedere le sue note per conteggi e copertura effettiva.
