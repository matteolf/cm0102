# Gold Edition — protezione valori durante l'intake

> For a fresh installation or an update, use the [complete Gold Edition 3.1.1 installer](README.md). The material below documents an earlier release.

A gioco chiuso, avvia `Gold-Intake-Isolation-1.0.0-Setup.exe` e seleziona
la cartella Gold Edition già installata. È un aggiornamento del programma:
richiede i file di gioco dell'installazione esistente e aggiunge anche
`game\Seasons\3.9.68.zip`. Il setup conserva una
copia dell'eseguibile precedente e non sostituisce Data, importazioni,
impostazioni o salvataggi. Comprende il codice degli aggiornamenti Debug,
3.9.68 e Native Pages citati nella conversazione.

Durante ogni intake il programma conserva i valori correnti dei giocatori già
presenti, inclusa la crescita maturata nella partita, e inizializza i nuovi.
La fusione dei valori migliori fra database resta una fase di preparazione
della nuova partita. Le posizioni destra/sinistra/centro indicate nel database
restano autorevoli; se mancano tutte, vengono conservate quelle risolte dal
motore per il nuovo giocatore. Se anche il motore non le fornisce, non viene
inventata una fascia.

La protezione vale per gli intake successivi all'aggiornamento. Non ricostruisce
valori già alterati in un vecchio salvataggio e non ricalcola le posizioni dei
giocatori già importati. Per verificare la segnalazione
specifica del 1° luglio 2001 occorrono il testo degli errori, i log ed
idealmente un salvataggio precedente all'intake. Le ulteriori modifiche grafiche
Under/preparatori/osservatori restano da confrontare con le catture originali,
che non erano allegate al testo recuperato.

Verifiche: dieci scenari del runtime con AddressSanitizer e UndefinedBehaviorSanitizer,
tra cui il passaggio giugno/luglio 2001, inserimento riuscito/fallito,
conservazione dello sviluppo al secondo intake, salvataggio del registro,
statistiche, lingua e interruzione del motore. Il test delle modifiche a un
giocatore esistente fallisce con il codice precedente e passa con la correzione.
Test posizioni superato; 4.000 confronti con la conversione originale superati.
Tredici test del catalogo e sette del registro simboli superati; un test del
catalogo con archivio esterno è saltato per assenza del campione.
L'installazione interattiva e il salvataggio dell'utente su Windows non sono
stati verificati.
Gli smoke test del gioco in modalità classica e widescreen non sono stati
eseguiti: in questo ambiente manca la cartella Data completa e mancano i
salvataggi di prova richiesti. I test del runtime sopra usano servizi originali
sostituiti da controlli isolati e non equivalgono a una prova della partita.

Compilazione Windows x64 e controlli PE (versione, icona, sole dipendenze
di sistema) superati. Codice della correzione: `d100f7d1`.
