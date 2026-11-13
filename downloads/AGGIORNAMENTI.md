# Aggiornamenti Windows Gold Edition

Ogni aggiornamento usa un nome distinto: `Gold-Update-AAAA-MM-GG-NN-Tema-Versione-x64-Setup.exe`. Il progressivo `NN` distingue gli aggiornamenti dello stesso giorno. Ogni nuovo setup e relativo checksum vengono pubblicati come nuovi file, conservando quelli precedenti.

## 13 novembre 2026 — 01 — Frecce attributi verificate

[Scarica Gold-Update-2026-11-13-01-Attribute-Arrows-1.0.0-x64-Setup.exe](Gold-Update-2026-11-13-01-Attribute-Arrows-1.0.0-x64-Setup.exe)

[Checksum SHA-256](Gold-Update-2026-11-13-01-Attribute-Arrows-1.0.0-x64-Setup.exe.sha256)

Le frecce già implementate nei profili sono verificate nei sorgenti e nei test: verde verso l'alto per crescita, rossa verso il basso per calo. Senza variazioni o storico nativo disponibile non viene mostrata una freccia. Le letture dello storico preservano i valori del giocatore.

Questo setup è cumulativo: include finestra/schermo intero nelle impostazioni Graphics, preparatore e collegamenti dentro game, avvio del preparatore dal menu e scrittura cataloghi a blocchi da 1 MiB con avanzamento e compressione esplicita.

Chiudere gioco e preparatore, installare nella cartella Gold Edition esistente e riaprire il profilo. Le frecce usano lo storico del salvataggio: non richiedono una nuova carriera. Test del renderer e dei gruppi superati; l'esecuzione interattiva su Windows non è stata verificata in questo ambiente.

## 13 novembre 2026 — 02 — Pacchetto consolidato e pulizia

[Scarica aggiornamento 02](Gold-Update-2026-11-13-02-Compact-Package-1.0.0-x64-Setup.exe)

Aggiorna il preparatore offline senza sostituire il gioco. Dopo l'installazione avvia **game/Compatta pacchetto giocatori**: converte i dati esistenti, senza rileggere gli ZIP, e ripulisce vecchie generazioni, CSV completo e temporanei. Il menu offre anche **Pulisci file elaborati**. Mantiene profili consolidati, CA/PA, errori e decisioni manuali; esclude non giocatori e nati prima del 1980. Dettagli in `docs/release/compact-player-package-02.md`.

## 13 novembre 2026 — 07 — Invio repo e correzioni CSV

[Scarica aggiornamento 07](Gold-Update-2026-11-13-07-Repo-Upload-CSV-1.0.0-x64-Setup.exe)

Aggiorna il preparatore mantenendo il gioco 06. **Invia alla repo** esporta i dati elaborati, li divide in parti da 20 MiB e li carica su origin/main tramite un clone temporaneo, senza cambiare branch o modifiche locali. Il reimport CSV conserva una copia dell'input, segnala action mancanti e accetta anche le date italiane GG/MM/AAAA. Usare **Reimporta correzioni CSV** nel preparatore aggiornato. Dettagli in `docs/release/preparer-repo-upload-07.md`.

## 13 novembre 2026 — 08 — Categorie intake

[Scarica aggiornamento 08](Gold-Update-2026-11-13-08-Intake-Category-1.0.0-x64-Setup.exe)

Include il gioco ricompilato: il controllo delle categorie usa il byte basso come il remover originale, così i byte superiori residui non disabilitano il salto delle ricerche vuote. Include il preparatore 07 con invio repo e correzioni CSV. Mantiene salvataggi e dati giocatori installati. Chiudere gioco e preparatore prima dell'installazione. Dettagli in `docs/release/intake-category-byte-08.md`.

Nel preparatore 08 le correzioni modificate e valide vengono applicate senza compilare `action`, anche per identità esistenti; quelle ancora non valide sono segnalate senza scartare le altre. Non serve `database.csv`. Il CSV selezionato resta conservato in `CSVBackup`.

## 13 novembre 2026 — 09 — Correzioni nelle colonne originali

[Scarica aggiornamento 09](Gold-Update-2026-11-13-09-CSV-Columns-1.0.0-x64-Setup.exe)

Le modifiche alle colonne original_* non bloccano più il file: vengono usate se il corrispondente valore proposto è invariato; se entrambi cambiano prevale la proposta. Non occorre action. Gioco e preparatore aggiornati, con tutte le correzioni 08. Si può reimportare il CSV modificato già conservato in CSVBackup. Dettagli in `docs/release/csv-columns-09.md`.

## 13 novembre 2026 — 10 — Schermate Under native

[Scarica aggiornamento 10](Gold-Update-2026-11-13-10-Native-Under-1.0.0-x64-Setup.exe)

Cornice del campionato Under con nove schede native, calendari/risultati completi del gruppo, filtri Totale/Casa/Trasferta, link nella stessa categoria, stampa e dettaglio partita. Ripristinato Ultima Partita e uniformati colori, intestazioni e griglie a prima squadra/riserve. Mantiene tutte le correzioni 09. I dati Under non registrati restano vuoti; Organizza amichevoli resta disattivato. Audit dei comandi e limiti in `docs/release/native-under-10.md`.
