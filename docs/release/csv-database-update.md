# Gestione CSV completa del catalogo

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

L'esportazione principale ora produce `database.csv`, una copia completa identificata dalla generazione del catalogo, oltre al report selettivo `correzioni.csv`, alla guida `GUIDA-CSV.txt` e al riepilogo persistente `risultato-CSV.txt`.

La reimportazione completa applica automaticamente le modifiche alle righe, elimina i giocatori le cui righe sono state rimosse e crea i giocatori delle nuove righe. I conteggi distinguono aggiunti, aggiornati, eliminati, esclusioni confermate e dati ancora da correggere. Le cancellazioni restano registrate anche contro future fusioni ZIP. Ripristino e modifiche richiedono una scelta esplicita nel CSV corrente. I file vecchi, chiavi false, duplicati e dati non validi non possono sovrascrivere il catalogo corrente. Il commit rimane atomico.

I messaggi indicano la riga e il campo da correggere. Codici e rimedi hanno spiegazioni italiane in `how_to_fix`/`cosa_correggere`, nel report e nella guida. Sono accettate date ISO e date italiane; la riga di controllo è testuale e ha lo stesso numero di colonne, per il round-trip Excel.

Due verifiche mirate passate: `player_import_native` con ASan/UBSan e `player_import_screen`. Il test nativo verifica sincronizzazione aggiunta/modifica/eliminazione con conteggi esatti, assenza di ricreazione degli eliminati dagli ZIP, rinomina persistente, cancellazione totale e ripristino, recupero di righe pre-identità, file obsoleti, duplicati, dati invalidi e rollback per errore di pubblicazione. Verifica anche la reimportazione del file esportato nella sua stessa posizione. Nessuna suite completa aggiuntiva.

Build Windows x64 incrementale: ricompilati i due file runtime modificati e collegato l'eseguibile completo con gli stessi oggetti tradotti e toolchain della build precedente; nessun entry point originale o ABI tradotta modificato. Installer: `Gold-CSV-Database-1.0.0-x64-Setup.exe`, per una Gold Edition completa già installata. Chiudere il gioco prima di installare. L'eseguibile precedente rimane con suffisso `.before-csv-database`.

La build conserva intake gennaio/giugno, contratti biennali, squadre Under e le altre modifiche precedenti. Il lavoro sui blocchi originali giugno/dicembre resta sospeso come richiesto dall'utente.

[Guida d'uso con esempi ed errori](../guida-csv-database.md).
