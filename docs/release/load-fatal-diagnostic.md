# Recuperare il motivo della chiusura a fine caricamento

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il log fornito arriva a «Carica Dati Partita 45/45», registra «skipped the box CD Not Required» e termina con il solo prefisso «recomp:». Il percorso fisico del salvataggio e G:/il mio drive/cmgames/Milan.sav. Non contiene il motivo della terminazione.

`rt_fatal` scriveva il prefisso e il ritorno a capo tramite `fprintf` intercettato dal logger persistente, ma il messaggio variabile tramite `vfprintf` diretto: il motivo veniva mandato solo alla console e mancava nel file. Ora formatta prima il messaggio e lo invia in un'unica chiamata, con prefisso FATAL, a console e log. Il codice di uscita resta 70.

Sono aggiunte tappe dopo il ritorno del loader originale, prima/dopo il ripristino delle statistiche e prima/dopo i riferimenti allenamento, con conteggi dei record. Gli errori di capacita allenamento riportano dimensione e puntatori. La ripetizione del medesimo percorso .sav non affolla piu il log.

Questa versione corregge la perdita della diagnosi; non dimostra ancora di correggere la causa della chiusura del salvataggio dell'utente. Nessuna riparazione dei dati viene inventata sulla base di un messaggio mancante. Rimangono i blocchi dell'intake durante e nella data del caricamento.

Installare a gioco chiuso `Gold-Load-Diagnostic-1.0.0-x64-Setup.exe`, riprovare una volta il caricamento e fornire il nuovo Gold-diagnostic.log. Il file .sav non viene riscritto da questo aggiornamento. Backup eseguibile `.before-load-diagnostic`; include le modifiche precedenti.

Test mirato: `python3 tests/host/check_fatal_log.py` superato. Compila ed esegue il vero rt_fatal e il logger persistente, verifica il messaggio formattato nel file e l'uscita 70. Build Windows x64 e NSIS completate. La chiusura specifica non e stata riprodotta senza il salvataggio o il motivo completo; il nuovo log e necessario per completarne la correzione.
