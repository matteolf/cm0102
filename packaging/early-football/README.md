# Primo pacchetto 1900–1950 — Gold 2.17

**1.843 profili candidati all'aggiunta**, raccolti da quattro Mondiali
(1930, 1934, 1938, 1950), dalle Olimpiadi 1908, 1912, 1924, 1936 e 1948,
e da 95 biografie individuali con nascita e carriera leggibili nelle fonti.
Il confronto iniziale ha escluso 28 persone già presenti, 30 casi con date
contrastanti e 46 con nazionalità non risolta. L'importatore ricontrolla anche
le identità aggiunte localmente: non aggiorna gli attributi delle persone già
presenti. Il numero effettivo sul singolo PC può quindi essere inferiore.

I dati biografici e le presenze nelle rose sono documentati dalle pagine
elencate in `players.json`. **CA, PA e attributi sono stime editoriali per
CM0102**, autorizzate dall'utente, non misurazioni storiche. Le 42 abilità
seguono il formato canonico del motore già usato dall'importatore. Le
valutazioni generali tengono conto di ruolo e presenze internazionali;
i protagonisti hanno valutazioni individuali. Dove il piede non è verificato
si usa una valutazione neutra sui due piedi, senza attribuire una dominanza.

94 nuovi profili hanno una fine carriera ricavata dalle biografie. Gli altri
1.749 sono limitati, per la nuova ammissione, all'ultima presenza documentata
nelle rose raccolte. Questa **non è dichiarata una data di ritiro**. Le persone
già nella partita proseguono la loro carriera e non vengono ritirate da questa
patch. I casi senza informazioni sufficienti sono conservati per la prossima
sessione, senza inventare nascite o ritiri.

1.111 profili hanno un club riconosciuto dal mondo Gold; 732 sono pronti come
svincolati, perché la vecchia squadra non è associabile con certezza a un club
esistente. Nessun club moderno viene sostituito con un predecessore soltanto
per somiglianza. Il file `Club-da-identificare.csv` conserva 374 gruppi
club/nazionalità dei giocatori, con nomi e fonti: verranno affrontati nella
sessione successiva, come richiesto dall'utente. La nazionalità in questo CSV
è quella dei giocatori e **non certifica la nazione del club**.

`Giocatori-aggiunti.csv` è un elenco informativo UTF-8 con BOM e separatore
punto e virgola, compatibile con Excel. Per le modifiche operative usare
l'esportazione/reimportazione del database nel programma: non è il suo CSV
operativo. Il bundle `EarlyFootballImports` usa lo stesso catalogo nativo
modificabile degli altri giocatori; correzioni ed eliminazioni locali restano
prioritarie. Un indicatore separato evita interferenze con i bundle 2.15/2.16.

Gli originali di ricerca sono `roster-research.json`, `biographies.json` e
`pending-biographies.json`; `audit.json` spiega esclusioni e duplicati.
`manifest.json` contiene conteggi, fonti e SHA-256. Non sono distribuiti
salvataggi o log privati. Questo è un primo lotto, non una ricostruzione
completa delle rose di ogni squadra mondiale tra il 1900 e il 1950.
