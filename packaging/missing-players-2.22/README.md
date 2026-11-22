# Gold 2.22 — giocatori mancanti e identità verificate

263 nuove identità ricercate confrontando nome completo, soprannomi, nascita,
nazionalità, catalogo installato e staff dei cinque database storici. Le 2.837
righe della precedente distribuzione 2.20 sono conservate byte per byte: il
pacchetto cumulativo contiene 3.100 profili. I risultati delle ricerche e i casi
ambigui esclusi sono nei JSON; `Giocatori-aggiunti.csv` è UTF-8 con BOM per Excel.

Prime osservazioni delle nuove identità: 1917 (1), 1921 (1), 1949 (54), 1954 (158), 1962 (11),
1970 (9), 1986 (8), 2022 (12), 2026 (9). Non si dichiara completa alcuna rosa.
170 club risolti; 93 destinazioni non risolte vengono distribuite come svincolati,
come richiesto. Gli attributi e CA/PA sono stime editoriali separate dai fatti
anagrafici, non valutazioni attribuite alle fonti. Piedi neutri se non documentati.

Gli anni delle sole rose documentano una presenza, non una carriera completa:
il limite di ammissione è l'ultima osservazione disponibile. Per le biografie
con carriera chiusa, `packaging/career-ends` ora prevale sugli ZIP successivi.
Il gioco non forza il ritiro di persone già attive in un salvataggio alternativo.

Riproduzione (il baseline deve essere la generazione referenziata nel manifest):

```
python tools/historical/build_missing_players.py --research packaging/missing-players-2.22/research.json --baseline /percorso/players-000660dc3e736cf0.bin --previous packaging/early-football-1000/EarlyFootballImports --output packaging/missing-players-2.22
python tools/historical/build_career_ends.py
```

Solo `current`, il catalogo e il pack della generazione attuale sono distribuiti.
Dopo la sincronizzazione riuscita, il preparatore elimina le generazioni obsolete
tramite la pulizia già esistente. Non cancella CSV di lavoro o salvataggi.

Su un catalogo reale di 582.898 persone, la fusione produce 584.053 persone:
Il risultato comprende i lotti cumulativi e la consolidazione delle identità duplicate.
Le identità già riconosciute non vengono aggiunte nuovamente (262 dei nuovi ID
sono aggiunti in quel catalogo specifico). Francesco Antonioli diventa una sola
identità, nato il 14/09/1969, CA145/PA170; altri Antonioli restano distinti.
Le correzioni e cancellazioni locali esplicite restano prioritarie.
