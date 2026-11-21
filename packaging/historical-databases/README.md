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

Questi sono i **file database nella repository**. Non sono stati mescolati al
catalogo moderno PlayerImports e non sostituiscono la cartella Data di una
partita esistente. Il manifest mantiene `runtime_enabled: false`: la scelta
delle partenze storiche e i filtri temporali del runtime devono ancora essere
completati prima di distribuirli come modalità giocabile.

Restano necessari il controllo delle date effettive e delle anomalie puntuali,
la fine carriera verificata per i ritiri e l'attivazione dello staff all'epoca
corretta. L'ultima stagione trovata in una fonte non è da sola una prova di
ritiro. Il 1965/66 contiene anche persone nate dopo l'inizio: non devono essere
attivate subito. Il 1971 ha soltanto giocatori associati alle persone, quindi
non si possono dichiarare allenatori importati da questa fonte.

Il filtro 1980 del catalogo moderno non viene applicato a questi archivi base.
Non è stato rimosso globalmente dal vecchio intake in assenza delle protezioni
sui ritiri. Nessun salvataggio personale è incluso.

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
nella carriera alternativa del giocatore. Il filtro precedente al 1980 conserva
un'eccezione soltanto per le identita storiche revisionate con fine carriera;
non viene tolto indiscriminatamente dagli archivi non verificati.

La copertura completa della fonte e in `legends-research.json`: 140.566 ruoli
giocatore associati a Staff, 22.727 persone senza ruolo giocatore. Il confronto
con tutte le fonti precedenti trova 138.605 corrispondenze candidate per nome e
nazione; altre 5 varianti famose sono documentate come gia presenti. Sono
ancora da verificare 1.931 righe, elencate in `legends-pending.csv` (UTF-8 BOM,
separatore punto e virgola). Questo file e un elenco di ricerca, non un CSV
nativo da reimportare: le date non documentate restano vuote. Gli attributi
orfani di una persona Staff sono elencati separatamente. La fonte completa
resta conservata, senza riempire il CSV operativo di duplicati.

Questa e un'integrazione parziale verificata, non la dichiarazione che tutti
i record o tutte le partenze storiche siano pronti. Il pacchetto moderno nella
repository contiene Pato corretto e 25 nuovi ingressi Legends: 395.639 giocatori
pronti. Il confronto con la generazione precedente conferma che tutte le
395.614 righe gia pronte sono identiche byte per byte. Le parti includono solo
la generazione corrente; CSV, salvataggi e vecchi cataloghi non sono distribuiti.
Le partenze storiche complete non sono ancora attivate.
