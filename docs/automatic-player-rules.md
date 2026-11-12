# Aggiornamento regole automatiche giocatori

Installer Windows x64: `downloads/Gold-Automatic-Players-1.0.0-x64-Setup.exe`.
Chiudi il gioco, esegui il setup e seleziona l'installazione Gold Edition esistente. Il programma precedente viene conservato con suffisso `.before-player-rules`; salvataggi e database originali non vengono riscritti.

Apri **Importa giocatori > Esporta database CSV** per applicare le regole al catalogo gia importato. Anche l'importazione ZIP applica la pulizia. Consulta `GUIDA-CSV.txt` per le modifiche e reimporta dal pulsante CSV: l'esito mostra aggiunte, aggiornamenti ed eliminazioni.

- Data di nascita incompleta: esclusione automatica dal catalogo attivo e dai CSV da correggere; fonte conservata nell'audit.
- Nome vuoto con cognome valido: accettato, anche nell'intake nativo.
- Fonte esplicitamente senza squadra: svincolato senza contratto. Nessun club inventato.
- Identita compatibili con stessa data e nazionalita: duplicati accorpati, migliori attributi conservati.
- Omonimi discordanti: una sola riga da verificare, proposta in base agli attributi; fonti conservate.
- Correzioni, eliminazioni persistenti e protezione contro CSV obsoleti conservate.

Verifiche mirate eseguite: `python3 tests/import/test_import.py` (ZIP/CSV, nuove regole, sincronizzazione CRUD, contatori, protezione duplicati/CSV obsoleti, eliminazioni persistenti, rollback atomico); CTest `historical_intake_free_agents` e `historical_intake_daily_windows` (2/2 superati). Compilazione PE x86-64 e installer NSIS riuscite. Non eseguita una partita completa su Windows.

L'analisi delle pause originali di giugno/dicembre resta sospesa come richiesto.
