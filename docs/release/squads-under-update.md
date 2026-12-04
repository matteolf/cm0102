# Aggiornamento squadre Under e ripristino updater 10 novembre

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

La build precedente era stata richiesta sulla base 67e95b02, precedente alle modifiche del pacchetto 2639347b. La patch sorgente di quel pacchetto è stata recuperata e applicata sopra il nuovo importatore CSV, senza rimuoverlo.

Ripristinati: mapping Prima Squadra/Riserve e spostamenti, menu manager senza prefisso del club, nazioni in background con Manage any team, nove riserve/cinque cambi, protezione della tabella allenamento durante l'intake, fallback in prima squadra se il club non ha riserve né Under utilizzabili. I club B/C rimangono destinazioni distinte: non si inventano trasferimenti alla squadra madre. Nessuna carriera spagnola/portoghese dell'utente è stata riprodotta qui.

Il motore attuale contiene venti posti per lato, undici titolari e nove riserve. Non è stata attivata una finta opzione da dodici riserve: il precedente updater documentava e applicava 9/5.

Ulteriore correzione: la categoria effettiva del giocatore viene inserita nel titolo nativo del profilo al callsite originale 0x871000 (ritorno 0x871005), prima della copia nei widget. Si elimina la vecchia ricerca del titolo in base alla sua posizione sullo schermo; tutte le categorie Under usano la propria etichetta, anche dopo promozione per età.

Calendario, risultati e classifica Under usano la cornice originale del club, griglie e scorrimento nativi, font standard, intestazioni, nomi cliccabili e colori di selezione. La pagina Prossima partita mostra l'incontro pendente più vicino, non tutto il calendario. I dati delle competizioni Under restano separati dai campionati senior.

Le righe originali Database.cpp 13126 (0x53b407) e human_manager.cpp 2826 (0x600c36) corrispondono rispettivamente a nazione nulla nel recupero della nazionale (0x53b3d0) e club nullo nel controllo allenatore (0x600a50). I corpi tradotti sono stati letti. Prima della pulizia nativa del nuovo giocatore viene ora impostata la nazione verificata del record: una riga dormiente non resta priva di nazione durante quel passaggio. Il rollback conserva la copia precedente della riga. È una correzione della precondizione di inizializzazione; senza la carriera e i messaggi completi non si dichiara riprodotto o risolto il caso specifico dell'utente.

Verifiche limitate ai cinque percorsi modificati: elenchi, menu manager, titolo profilo (tutte le Under), calendario/classifica Under e intake del 1 luglio. Nessuna suite completa o lunga simulazione.

Installazione: chiudere il gioco ed eseguire `Gold-Squads-Under-1.0.0-x64-Setup.exe` nella cartella della Gold Edition completa già installata. La copia dell'eseguibile precedente usa il suffisso `.before-squads-under`. Salvataggi e importazioni personali restano al loro posto. Il nuovo CSV degli esclusi è incluso.
