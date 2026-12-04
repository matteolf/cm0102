# Club storici — Gold 2.18

Corregge le 732 assegnazioni senza club del lotto 1900–1950 di Gold 2.17.
Le identità, le date e gli attributi dei 1.837 profili rimangono invariati.

Associazioni confermate dall’utente: Wisła Kraków → Wisla Krakow;
Royal Beerschot → Germinal Beerschot; Olympique Lillois → Lille;
Nacional → Nacional Montevideo; RC Paris → Racing Club de Paris.
Tallinna Kalev viene creato quando assente, senza confonderlo con Sillamäe Kalev.

Il registro `clubs.tsv` contiene 664 club da conservare, inclusi quelli già
riconosciuti. Il piano comprende 273 denominazioni assenti nel database storico
di riferimento. Il numero effettivo creato dipende dai club già presenti nei dati della carriera:
i record esistenti vengono riutilizzati e quelli estinti riattivati.
Nel controllo 1900: 258 nuovi e 13 riattivati, tutti senza competizioni;
nel controllo 2001: 296 nuovi e 22 riattivati. Tutti i 664 club sono conservati.
Non vengono creati campionati o coppe né assegnati a quelli esistenti.
I club già esistenti mantengono le proprie competizioni.

I giocatori entrano nei club tramite le normali regole temporali dell’intake:
non si inseriscono insieme calciatori appartenenti a epoche diverse.
Le nuove squadre vengono costruite nella creazione di una **nuova partita**.
Non si ridimensiona la tabella club dei salvataggi esistenti e non si
riscrivono i trasferimenti delle carriere già iniziate.

`Assegnazioni.csv` (UTF-8 BOM, separatore punto e virgola) elenca le correzioni.
`clubs.json` conserva nomi sorgente e giocatori. Nei casi senza un paese
indipendentemente documentato, viene usato il paese del roster sorgente come
inferenza domestica, esplicitamente segnalata in `country_basis`.
Reputazione 2000 e strutture/colori da modello nazionale sono valori di gioco,
non ricostruzioni storiche certificate. Le rose mondiali restano incomplete.

La sincronizzazione corregge solo il club di profili ancora identici al
pacchetto originale 2.17. Correzioni ed eliminazioni locali hanno precedenza.
Non eliminare il catalogo originale 2.17 prima della sincronizzazione.
Le generazioni temporanee di sviluppo sono escluse dal pacchetto.

Rigenerazione: `python tools/historical/resolve_early_clubs.py --output packaging/historical-clubs`.
