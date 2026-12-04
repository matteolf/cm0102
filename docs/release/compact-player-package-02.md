# Aggiornamento 02 — Pacchetto giocatori consolidato

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Installare a gioco e preparatore chiusi nella Gold Edition esistente, aggiornata al preparatore offline del 13 novembre. Il setup sostituisce solo `game/add from downloaded database.exe`, conservandone una copia `.before-update-02`; non sostituisce l'eseguibile del gioco e conserva le sue correzioni. Formati catalogo v5 e pacchetto BOSINPK1 rimangono compatibili.

Avviare **game > Compatta pacchetto giocatori** (nuovo collegamento), oppure aprire `add from downloaded database.exe` e premere il pulsante omonimo. Converte i dati gia salvati senza rileggere i 26 ZIP, rigenera i file derivati e le tabelle nomi, poi pulisce gli obsoleti. **Pulisci file elaborati** permette di ripetere la pulizia separatamente. Il menu include anche preparazione ZIP e reimportazione correzioni CSV.

## Cosa cambia

- I profili accettati sono conservati una volta nel catalogo compatto. La cronologia ridondante dei profili accettati non viene piu accumulata; restano le firme e i nomi degli archivi acquisiti, le proposte degli errori e le decisioni manuali. Gli ZIP originali rimangono la fonte integrale.
- La lettura dei vecchi cataloghi verifica il CRC originale in streaming e scarta i duplicati accettati durante la lettura, senza allocare l'intero storico multi-GB.
- Gli import successivi confrontano i nuovi dati con i profili consolidati. CA seleziona il profilo completo migliore, PA mantiene il massimo secondo le regole esistenti. Correzioni e cancellazioni persistenti restano prioritarie. I conflitti continuano a produrre proposte da verificare; non diventano ingressi automatici.
- Lo spazio cresce per nuove persone, archivi o decisioni/errori da conservare, non per milioni di copie dei giocatori gia accettati. Non si puo promettere dimensione fissa se vengono aggiunte persone nuove.
- Staff senza profilo giocatore e nati prima del 01-01-1980 sono esclusi; il filtro usa date reali normalizzate, anche nella conversione.
- La preparazione e la conversione esportano solo `correzioni.csv` e la guida/riepilogo, non il CSV completo. L'API esplicita di esportazione completa resta disponibile per compatibilita; non e invocata dal nuovo flusso offline.
- Fasi visibili: lettura/consolidamento dello storico, filtro, esclusioni, indicizzazione, ordinamento, unione, scrittura a blocchi e sincronizzazione.

## Pulizia

Dopo verifica CRC di catalogo e pacchetto correnti vengono eliminate tutte le generazioni precedenti, il vecchio `database.csv`, i temporanei noti di CSV/pack/manifest e `staging/entry.dat`. Il risultato riporta MiB rimossi e problemi di eliminazione delle generazioni. La generazione attiva, gli errori/correzioni, i pacchetti runtime nuovi/base e le tabelle ancora utilizzabili rimangono. Nessun salvataggio di carriera o ZIP originale viene cancellato. Se i dati correnti non superano la verifica, la pulizia viene rifiutata.

## Distribuzione

`tools/players/export_ready.ps1` esporta la sola generazione corrente e i file runtime in `packaging/player-data`. L'installer completo gia colloca questo albero in `game/PlayerData`, percorso di fallback letto dal gioco. Anche il nuovo setup supporta `PLAYER_DATA` opzionale per includere un pacchetto esportato. L'aggiornamento pubblicato non contiene il pacchetto privato da 395.477 persone del PC dell'utente, che non e stato caricato qui: lo converte sul posto.

## Verifiche

`tests/import/test_consolidated.py` superato: catalogo legacy sintetico da 8.485.416 a 5.416 byte con file giocatori identico; correzioni e cancellazioni conservate; import successivo con CA 120, PA massima precedente 200 e profilo completo della CA migliore; nessuna ricreazione del cancellato; filtro 1979/non giocatori; CSV errori; rimozione obsoleti e rifiuto della pulizia su CRC corrotto. Questa misura e una fixture, non una stima del pacchetto dell'utente.

Suite preesistente `tests/import/test_import.py` ASan/UBSan superata (ZIP/CSV, CRUD esplicito legacy, contatori, duplicati, correzioni, rollback e protezioni). Compilazione MinGW x64 del preparatore e installer NSIS completate. Interfaccia Windows e pacchetto privato di 26 ZIP non eseguiti sul PC dell'utente in questo ambiente.
