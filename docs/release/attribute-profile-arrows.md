# Frecce di variazione attributi nel profilo

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Nel profilo giocatore le variazioni degli attributi standard usano gli stessi dati della schermata Allenamento: freccia verde verso l'alto per crescita, rossa verso il basso per peggioramento. Valore invariato o dati di allenamento non disponibili: nessuna freccia. Non si confronta il giocatore con il database originale e non si inventa una variazione per attributi aggiuntivi privi dello storico nativo.

Il collegamento alla costruzione dei valori e al disegno dei widget era gia presente. Il controllo precedente richiedeva una cella larga sei volte il raggio della freccia: una cella numerica da 16 pixel con altezza 14 veniva esclusa. La freccia ora occupa cinque pixel nel margine iniziale del valore e rimane visibile nella colonna stretta senza coprire i numeri. Vale anche quando colori attributi e gruppi sono disattivati. Le intestazioni e i campi non numerici non ricevono frecce.

La lettura della variazione nativa ripristina integralmente dati giocatore, staff, sei byte di storico allenamento e stato CPU/FPU. Anche un'interruzione ripristina i dati. Le frecce sono invalidabili al cambio scheda/profilo e non vengono associate a un widget di un'altra schermata.

Verifica automatica `attribute_trends`: superata. Usa il servizio di produzione e il renderer reale per verificare pixel verdi/rossi, direzione, valori invariati, celle strette, separazione dai numeri, reset/cambio schermata, assenza di storico e ripristino dei dati dopo callback o interruzione. La routine nativa dell'allenamento viene simulata nel test; non e stata verificata una sessione interattiva completa su Windows.

Installer cumulativo verificato il 13 novembre 2026: `Gold-Update-2026-11-13-01-Attribute-Arrows-1.0.0-x64-Setup.exe`. Chiudere gioco e preparatore prima di installare nella Gold Edition esistente. Il precedente programma viene conservato con suffisso `.before-new-game-players`. Riaprire il profilo: non occorre una nuova carriera per visualizzare lo storico disponibile. Include le correzioni cumulative per preparazione ZIP, scrittura a blocchi del catalogo, preparatore dentro game, avvio dal menu e scelta schermo intero/finestra.

Controllo di questa revisione: collegamenti profilo → selezione attributo → creazione valore → disegno widget presenti. Test `attribute_trends` con ASan/UBSan e renderer di produzione superato; test dei gruppi superato; build Windows aggiornata senza sorgenti arretrati. La logica delle frecce è già implementata e viene distribuita nel nuovo setup verificato. Gli aggiornamenti successivi usano un nuovo nome, con data e progressivo; i file pubblicati sono conservati.
