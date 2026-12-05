# Database storici integrati — Gold 2.16

Questi sono i database distribuiti dall'installer, già preparati per il motore
Gold. Gli archivi sorgente originali rimangono in `../historical-databases`.
Non serve un lettore aggiuntivo né reimportare manualmente gli ZIP.

| Fonte | Persone Staff | Profili giocatore | Profili non giocatore |
| --- | ---: | ---: | ---: |
| 1965/66 | 29.590 | 22.907 | 6.771 |
| 1970/71 | 14.032 | 10.368 | 3.666 |
| 1984/85 | 73.099 | 66.024 | 7.731 |
| 1993/94 | 45.615 | 36.630 | 9.289 |
| 1998/99 | 42.672 | 33.206 | 9.950 |

Una persona può avere entrambi i profili: le colonne non si sommano. Il 1970/71
non fornisce allenatori: sono recuperati dalla precedente fonte 1965, con
controlli di identità e di epoca. I numeri indicano il contenuto preparato,
prima del filtro temporale applicato alla data scelta.

## Utilizzo e copertura

In **Nuova partita** si conferma la data iniziale prima di scegliere i
campionati. Gold carica automaticamente i dati in base all’anno di partenza,
compreso tra **1900 e 2998**. Per le partenze precedenti al 1965 usa come
riferimento la struttura del 1965 e filtra i profili fuori epoca. La copertura
delle rose del 1900 è parziale.

I formati Gold restano: definizioni delle competizioni native, appartenenze
alle divisioni e regole già salvate. Non vengono ricostruiti campionati o
confini territoriali di ogni epoca. Le tabelle delle competizioni 11/12/16
restano identiche alla base 3.9.68. Club e persone storiche sono mappati su
questa struttura, senza equiparare ID numerici appartenenti a fonti diverse.
Il gioco applica ai record le denominazioni documentate per l'epoca. Le fonti
e gli intervalli verificati sono in
[`historical-competition-names.tsv`](../../docs/research/historical-competition-names.tsv).
Dove manca una voce applicabile, il nome visualizzato deriva dai dati caricati.
Per le coppe Intercontinentale, Interamericana e Supercoppa europea prima
degli albi d’oro continentali, due club reali sono selezionati dai continenti
previsti;
formato, numero di partecipanti e calendario rimangono quelli Gold. Anche
l’accesso UEFA riempie la casella del detentore mancante con un club idoneo,
limitando questo ripiego alle prime epoche e senza scrivere albi d’oro fittizi.

Il pacchetto supplementare contiene **185.808** identità giocatore storiche.
Il catalogo è modificabile tramite gli strumenti CSV già presenti: non è un
secondo elenco immutabile che ripristina le eliminazioni dell'utente. Nella
prova di fusione con il catalogo 2.15 risultano **581.061 giocatori pronti**;
il numero locale dipende dalle proprie correzioni ed eliminazioni.

## Epoca, duplicati e fonti

Il limite di nascita 1980 è rimosso. Le nascite sono confrontate con le fonti
per nome, nazionalità, club e identità; nessun semplice spostamento globale
dell'anno basato sul nome dello ZIP. Le date vuote convenzionali 1900 non sono
usate come date vere. Giocatori e staff della stessa persona restano un'unica
identità. Un profilo tecnico successivo non compare mentre la persona gioca.

I ritiri documentati impediscono nuovi ingressi fuori carriera. Quando non
c'è una fine carriera verificata, l'ultima osservazione da giocatore limita le
nuove ammissioni: **non è dichiarata come data di ritiro**. Una persona già
attiva nella carriera salvata non viene ritirata forzatamente. Prima del 2001
la creazione evita la materializzazione massiva dei futuri ingressi: il
recupero limitato nel normale ciclo del gioco verifica il catalogo nel tempo.

Ogni `*-audit.json` conserva ID sorgente, motivi di esclusione e correzioni.
`native-key-audit.json` registra zero chiavi native mancanti per tutti i cinque
pacchetti. Manifest e parti del catalogo contengono SHA-256 e generazione.
Le fonti con data o identità non ricostruibile non sono ammesse inventando dati.

Correzioni puntuali documentate:

- Attilio Maldera: 18 aprile 1949, carriera giocatore terminata nel **1979**;
  non confonderlo con Aldo Maldera (1987).
  [Wikipedia](https://it.wikipedia.org/wiki/Attilio_Maldera),
  [Museo Grigio](https://museogrigio.it/calciatori_dett.php?id=127).
- Carlo Ancelotti: 10 giugno 1959, fine carriera 1992, successivo profilo tecnico.
  [Biografia](https://carloancelotti.it/en/bio/),
  [UEFA](https://www.uefa.com/newsfiles/114744.pdf).
- Alex Ferguson: 31 dicembre 1941, fine carriera 1974; Arsène Wenger:
  22 ottobre 1949, fine carriera 1981. Club delle rispettive fonti mantenuti.
  [Ferguson](https://en.wikipedia.org/wiki/Alex_Ferguson),
  [Wenger/UEFA](https://www.uefa.com/newsfiles/458764.pdf).
- Lo Steven Gerrard scozzese del 1959 è un omonimo distinto da quello inglese
  del 1980; nazionalità e club differenti impediscono la fusione.

I 25 ingressi Legends verificati restano inclusi dalla 2.15. I 1.931 candidati
ancora privi di nascita verificata restano sospesi e non gonfiano il catalogo.

## Ricostruzione per manutentori

Gli script `tools/historical` sono strumenti di preparazione, non programmi
necessari all'utente finale. `build_worlds.py --help` documenta i percorsi per
base, sorgenti, catalogo corrente e indice di osservazioni facoltativo;
`rebuild_pool.py` ricostruisce il supplemento e `register_worlds.py` aggiorna
le firme. `package_worlds.py` pubblica solo la generazione corrente in parti
inferiori al limite GitHub. L'indice di ricerca non è distribuito: i risultati
preparati, gli audit e i pacchetti verificati sono versionati direttamente.
