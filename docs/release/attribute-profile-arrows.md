# Frecce di variazione attributi nel profilo

Nel profilo giocatore le variazioni degli attributi standard usano gli stessi dati della schermata Allenamento: freccia verde verso l'alto per crescita, rossa verso il basso per peggioramento. Valore invariato o dati di allenamento non disponibili: nessuna freccia. Non si confronta il giocatore con il database originale e non si inventa una variazione per attributi aggiuntivi privi dello storico nativo.

Il collegamento alla costruzione dei valori e al disegno dei widget era gia presente. Il controllo precedente richiedeva una cella larga sei volte il raggio della freccia: una cella numerica da 16 pixel con altezza 14 veniva esclusa. La freccia ora occupa cinque pixel nel margine iniziale del valore e rimane visibile nella colonna stretta senza coprire i numeri. Vale anche quando colori attributi e gruppi sono disattivati. Le intestazioni e i campi non numerici non ricevono frecce.

La lettura della variazione nativa ripristina integralmente dati giocatore, staff, sei byte di storico allenamento e stato CPU/FPU. Anche un'interruzione ripristina i dati. Le frecce sono invalidabili al cambio scheda/profilo e non vengono associate a un widget di un'altra schermata.

Verifica automatica `attribute_trends`: superata. Usa il servizio di produzione e il renderer reale per verificare pixel verdi/rossi, direzione, valori invariati, celle strette, separazione dai numeri, reset/cambio schermata, assenza di storico e ripristino dei dati dopo callback o interruzione. La routine nativa dell'allenamento viene simulata nel test; non e stata verificata una sessione interattiva completa su Windows.

Installer: `downloads/Gold-Attribute-Arrows-1.0.0-x64-Setup.exe`. Chiudere il gioco, eseguire il setup e scegliere l'installazione Gold Edition esistente; il precedente eseguibile viene conservato con suffisso `.before-attribute-arrows`. Riaprire il profilo: non occorre una nuova carriera. Include le precedenti correzioni di ZIP/CSV e del salvataggio delle importazioni. Compilazione Windows x64 e installer NSIS completate.
