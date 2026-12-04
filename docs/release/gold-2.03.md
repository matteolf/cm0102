# Gold Edition 2.03

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

[Scarica aggiornamento Windows x64](https://github.com/matteolf/cm0102/raw/refs/tags/v2.0.3/downloads/Gold-Update-2.03-x64-Setup.exe).

Chiudi il gioco, avvia il setup e seleziona la cartella della Gold Edition 2.0 già installata. Comprende le modifiche 2.01 e 2.02. Conserva salvataggi, impostazioni e database personali; crea una copia del precedente eseguibile `.before-2.03`.

- Ripristina il logo Gold Edition anche sulle installazioni complete con la grafica della versione precedente.
- Impostazioni, scheda Setup: **Ricerca attributi nascosti**, disattivata per impostazione predefinita. Off nasconde Nascoste e ignora le relative soglie senza cancellarle. Riattivandola tornano disponibili. I risultati vengono invalidati anche cambiando opzione.
- Elimina dalla visualizzazione le news di infortunio/recupero relative a persone non visibili o prive di un profilo giocatore valido. Le vecchie sono segnate lette, le nuove non vengono consegnate. Restano le notizie valide e la simulazione degli infortuni.
- Dopo un caricamento riuscito controlla il registro intake già salvato nella carriera. Attende due pause della schermata principale, poi esamina piccoli blocchi: massimo 8192 voci o circa 1,5 ms di scansione, e una sola attivazione per pausa. Il costo dell’attivazione nativa può superare questo limite di scansione. Non legge ZIP/cataloghi e non espande tabelle. Verifica identità e stato prima di attivare, senza duplicare o sovrascrivere giocatori già attivi. Mantiene i contratti di due anni previsti dall’intake.

Il controllo recupera giocatori già preparati nel registro della carriera e ormai eleggibili; non aggiunge nuovi pacchetti ZIP esterni importati dopo la creazione della partita.

Verifica: sette test automatici mirati con ASan/UBSan superati (opzioni, persistenza, intake e compleanni bisestili, news, ricerca nascosta, aggiornamenti). I due test intake sono stati ripetuti dopo l’ultima modifica alle protezioni di caricamento. Compilazione Windows x64 e confronto dei file estratti dal setup. Nessuna sessione interattiva Windows o misurazione dei tempi su salvataggi reali effettuata.
