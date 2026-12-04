# Gold Edition 2.02 — ricerca Nascoste e pannelli Under

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica il setup Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.2/downloads/Gold-Update-2.02-x64-Setup.exe).

A gioco chiuso, avviare il setup di aggiornamento e selezionare l'installazione completa Gold Edition 2.0. Avviare poi `Avvia Gold Edition.lnk`. La versione visibile è 2.02 (risorsa Windows 2.0.2). Il programma precedente viene conservato come `.before-2.02`; il backup `.before-2.01` viene rimosso solo dopo la sostituzione del programma. Non vengono rimossi o spostati salvataggi, database, ZIP o impostazioni.

## Ricerca giocatore e staff

In **Filtri**, accanto a **Generale** e **Caratteristiche**, compare **Nascoste**. La finestra mantiene cornice, titolo, schede, pulsanti OK/Annulla/Cancella e ridimensionamento del gioco originale. La nuova pagina usa le stesse celle verdi e lo stesso carattere dei filtri nativi.

Contiene Adattabilità, Partite importanti, Continuità, Calci d'angolo, Scorrettezza, Forma fisica naturale, Propensione infortuni, Lealtà, Uno contro uno, Rigori, Versatilità, CA e PA. L'ordine e i valori corrispondono alla quarta colonna del profilo; Uno contro uno e Rigori usano le stesse conversioni native.

Il percorso veloce originale per le ricerche senza filtri viene mantenuto solo quando non ci sono vincoli nascosti: anche una ricerca con la sola CA o PA passa quindi dal predicato reale.

I pulsanti − e + impostano la soglia minima: 1–20 per gli attributi e 1–200 per CA/PA. Il valore iniziale 1 equivale a nessuna restrizione, come nei filtri originali. Tutti i vincoli nascosti attivi devono essere soddisfatti, insieme ai filtri Generale/Caratteristiche. Non vengono modificati i valori dei candidati e non occorre attivare la visualizzazione degli attributi nel profilo.

**OK** applica e ricalcola la ricerca, **Annulla** scarta le modifiche, **Cancella** nella scheda Nascoste azzera solo i vincoli di quella scheda. Le soglie sono separate per manager e per ciascuna delle dieci liste e vengono conservate nella partita. I vecchi salvataggi senza queste soglie continuano a caricarsi. Le partite salvate dalla 2.02 richiedono una versione che legga il nuovo suffisso opzionale; mantenere le copie precedenti per tornare a una vecchia versione.

Adattabilità e Lealtà sono presenti anche nei dati staff. Nella ricerca Staff, CA e PA vengono lette dal record non giocatore; per i doppi ruoli la ricerca Giocatore usa le abilità da calciatore, la ricerca Staff quelle da tecnico. Gli altri campi della quarta colonna richiedono un record calciatore: una soglia attiva su questi campi esclude chi non lo possiede. I file di ricerca del formato originale non includono il nuovo suffisso della partita.

## Pannelli Under

Il calendario squadra riprende le sei colonne native e i pesi `5:10:2:1:12:3`, con avversario, posizione nel proprio campionato Under, campo, competizione e risultato; caratteri distinti per data/risultato, nome squadra e dettagli, secondo `add_club_fixture_row` originale. I colori sono letti dalla palette del gioco, senza colori fissi sostitutivi. I comandi stagione/organizza usano le posizioni native, la testata stagione è allineata e la lista parte a +65 dal pannello.

La classifica usa le undici colonne native `4:2:16:0:4:4:4:4:4:4:4`, comprese le colonne di servizio e lo spazio originale, con intestazioni e punti nel carattere 1, statistiche nel carattere 2 e squadre nel carattere 3. Il numero di righe visibili deriva dall'altezza del carattere 3, come nei pannelli originali, invece di imporre venti righe. I pannelli squadra rispettano entrambi i limiti superiore e inferiore ricevuti dal renderer nativo.

Prossima partita riprende la striscia superiore nativa a 110–360 e 530–780, i controlli alti 20 e l'intestazione a +25/+60. Le informazioni usano l'altezza nativa senza sovrapporre le righe. Mantiene squadre, data, risultati e azioni del campionato Under; i dati senior non vengono sostituiti ai dati Under.

## Verifiche

Test ASan/UBSan: tredici soglie reali, isolamento manager/lista, scheda e controlli nativi, OK/Annulla/Cancella, composizione con il predicato originale, staff senza record calciatore, checksum/lettura del salvataggio anche accanto al suffisso rigenerati; regressioni su navigazione Under, calendario/classifica, profilo e pagina Aggiornamenti. Build Windows x64 e confronto del programma estratto dal setup con la build. Non è stata eseguita una sessione interattiva Windows né un confronto pixel delle tre schermate.
