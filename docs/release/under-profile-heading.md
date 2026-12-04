# Squadra Under nel titolo del profilo

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il titolo dei giocatori con club viene disegnato dal testo con collegamenti nativo `comp_text` (0x4aeaf0), attraverso quattro percorsi del profilo. La precedente correzione agiva soltanto sul titolo semplice 0x803f30 chiamato a 0x871000, saltato da quei percorsi: per questo il titolo restava «Milan Riserve».

Il renderer ora prende la categoria effettiva dall'assegnazione del giocatore e sostituisce il solo suffisso dopo il collegamento al club, per esempio **29. Massimo De Martin (Milan Under 18)**. Restano intatti numero di maglia, token e destinazioni dei collegamenti al giocatore e al club, lingua e impaginazione nativa. Funziona per Under 20/18/16/14 e per i rientri alla prima squadra; senza un'assegnazione esplicita usa il titolo nativo. Il nome del club e i dati di squadra non vengono rinominati.

Il testo corretto viene prestato al renderer soltanto durante la chiamata. Al termine si ripristina il puntatore originale, di cui l'oggetto nativo mantiene la proprieta: nessuna scrittura del nuovo testo in un buffer nativo troppo corto, nessuna modifica delle assegnazioni o dei salvataggi.

Verifica mirata `player_actions` superata: quattro ritorni nativi del titolo, tutte le Under, ritorno alla prima squadra e chiamate estranee invariate. Il test esegue anche il wrapper `comp_text` di produzione, verificando testo ricevuto dal renderer, numero/collegamenti conservati e ripristino del buffer originale. Il disegno nativo viene simulato; nessuna sessione interattiva Windows completa verificata.

Installer Windows x64: `downloads/Gold-Under-Profile-1.0.0-x64-Setup.exe`. Installa a gioco chiuso nella Gold Edition esistente, poi riapri il profilo. Non serve una nuova carriera o spostare nuovamente il giocatore gia assegnato a una Under. Backup dell'eseguibile `.before-under-profile`. Include le precedenti modifiche di Prepara database, filtro dal 1980, compressione, importazioni e frecce attributi. Compilazione Windows e NSIS completate.
