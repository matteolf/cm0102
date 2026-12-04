# Aggiornamento giocatori 3.9.68 e attributi migliori

> For a fresh installation or an update, use the [complete Gold Edition 3.1.1 installer](README.md). The material below documents an earlier release.

Chiudi il gioco e avvia **Gold-Players-3968-1.0.0-Setup.exe**, scegliendo la
cartella della Gold Edition installata. Aggiorna il programma e aggiunge
`game\Seasons\3.9.68.zip`; conserva Data, salvataggi e impostazioni. Include
anche Debug mode e le correzioni precedenti. Per un PC senza il gioco usare
prima il pacchetto completo indicato nel README, poi questo aggiornamento.

Prima di creare una nuova partita:

1. Apri **Importa giocatori > Seleziona ZIP** e seleziona
   `game\Seasons\3.9.68.zip`, insieme agli altri database desiderati.
2. **Riseleziona una volta tutti gli ZIP importati con le versioni precedenti**:
   la vecchia cache scartava gli attributi delle fonti successive. I vecchi
   giocatori rimangono conservati, ma quei valori si recuperano solo rileggendo
   gli archivi di origine.
3. Esegui **Prepara database**, controlla il rapporto e crea la nuova partita.

Per la stessa identità vengono uniti i migliori valori di tutte le stagioni:
capacità, potenziale, reputazioni, ruoli, qualità positive e personalità usano
il massimo; scorrettezza, propensione agli infortuni e controversia usano il
minimo. Zero/sconosciuto non prevale su un valore noto. Per i potenziali casuali
-1/-2 si usa la stessa valutazione già adottata dall'importazione (130/175).
La data di nascita, il club e le verifiche delle identità restano indipendenti
dalla scelta degli attributi. I valori mancanti vengono completati dal codice
originale CM prima della conversione nel formato interno.

La regola si applica anche ai giocatori del database iniziale, prima
dell'inizializzazione originale; non reimposta lo sviluppo dei giocatori quando
si carica una partita già in corso. Lo ZIP non cambia automaticamente il
Data di base e non forza identità ambigue o club assenti dal mondo caricato.
Resta il requisito dei 12 anni compiuti.

I nomi inglesi del catalogo sono ora risolti anche con club/nazioni tradotti
nell'interfaccia. Gli slot riservati agli ingressi futuri sono esclusi dalla
ricerca persone dei file di configurazione: impedisce il caso riprodotto
`Database.cpp 13126` durante la creazione della partita.

Verifiche: test importazione con sanitizzatori, 24 ordini degli archivi e
migrazione del catalogo; test runtime degli attributi iniziali e dei nomi
tradotti; 4.000 conversioni confrontate con l'originale; parità byte per byte
fra esportatore Python e importatore nativo su 88.693 identità pronte del
3.9.68. Le altre 32.825 richiedono verifica e non vengono forzate. Compilazione
Linux/Windows e controllo del pacchetto Windows completati. Creazione completa di una partita Linux con supplemento 3.9.68 su base 3.9.60 verificata fino alle prime notizie; non tutti i club del catalogo esistono nel mondo ridotto. L'installazione interattiva su Windows resta da verificare.

Dettagli tecnici: `docs/research/2026-11-09-best-attributes-and-3968.md`.
