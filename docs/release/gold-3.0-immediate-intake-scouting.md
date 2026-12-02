# Intake iniziale e scouting Barcellona

La creazione ora riserva la priorità ai giocatori che hanno già compiuto 12 anni
alla data selezionata: due passaggi deterministici, prima attivi e poi futuri
compleanni. Il codice non introduce probabilità o sorteggi. I futuri intake non
possono più consumare prima di loro gli slot disponibili. Anche le partenze
anteriori al 2001 inseriscono subito gli attori già idonei, conservando il filtro
sulle carriere concluse. Nomi, nazionalità e club devono comunque essere risolti;
le incongruenze restano segnalate nei log, senza affiliazioni arbitrarie.

Il controllo con una sola posizione disponibile e il futuro giocatore prima
nell'ordine del catalogo inserisce subito il quattordicenne (2022 e 1950).
Il caso storico conserva attributi esistenti, compleanni e fine carriera.

ScoutingImports aggiunge Balcells, Aparicio, Farrés, Kande, Franco, Moré e Gallardo.
Fonti, date e metodo: packaging/scouting/barcelona-u14-2026.json. Cinque profili
hanno CA/PA derivate dai punteggi MG; dove sono disponibili gli aggregati o i
valori individuali, si derivano anche le qualità tecniche/mentali/fisiche/difensive.
Sono stime editoriali, non attributi CM ufficiali. La crescita resta quella del
gioco. Moré e Gallardo non hanno una scheda numerica sufficiente: CA di base 50,
PA variabile -1 e qualità non documentate a zero per inizializzazione nativa.
Nessun carattere, propensione agli infortuni o data di ritiro inventati.

Le date di Aparicio e Kande hanno solo l'anno confermato: il 2013 resta
confermato e un giorno pseudocasuale riproducibile, autorizzato dall’utente, è
marcato esplicitamente come stimato. Gli altri cinque
compleanni provengono dalla rosa pubblicata dall'organizzatore del torneo 2025.
La nazione è quella indicata dalle schede di scouting, non dedotta dal cognome.

Il bundle usa un marcatore separato ed è additivo: rispetta modifiche/eliminazioni
locali. Verifica: tutti e sette disponibili una sola volta al Barcellona; seconda
installazione senza nuove importazioni. Durante la fusione il consolidatore
esistente unisce anche 26 duplicati precedenti del catalogo di prova. Il catalogo
principale in parti non è stato riscritto: il piccolo bundle separato viene
incluso nell'updater e nel nuovo setup completo e fuso prima del primo avvio.

I nuovi nomi sono preparati per le nuove carriere. Nei salvataggi il recupero
richiede nomi già disponibili e capacità riservata: non si promette inserimento
di tutti i nuovi profili in qualunque vecchio salvataggio. Il caso Camarda con
nomi disponibili e slot libero resta coperto dalla correzione precedente.
Compilazione Windows e controlli pacchetto eseguiti; nessuna partita completa
con il database specifico dell'utente né installazione interattiva Windows.
