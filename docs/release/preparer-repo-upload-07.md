# Preparatore 07: invio alla repo e correzioni CSV

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Il setup `Gold-Update-2026-11-13-07-Repo-Upload-CSV-1.0.0-x64-Setup.exe` aggiorna il preparatore dentro `game`, senza sostituire il gioco 06 o i salvataggi. Chiudere gioco e preparatore prima di installarlo nella Gold Edition esistente.

## Invia alla repo

Aprire **add from downloaded database → Invia alla repo**, oppure `game/Invia alla repo.lnk`, e selezionare il clone locale, per esempio `C:\cm0102`. Occorrono Git installato, identità Git configurata e accesso in scrittura a origin su GitHub. Il programma mostra destinazione e risultato.

L'esportazione legge il pacchetto preparato sotto `%APPDATA%\cm0102`; non rilegge gli ZIP. Un clone temporaneo di `origin/main` riceve esclusivamente manifest e parti ZIP da 20 MiB sotto `packaging/player-data-upload`. Il programma crea il commit e tenta il push senza forzarlo. Il clone scelto, il suo branch, lo stash e tutte le modifiche locali rimangono intatti. Non vengono inclusi CSV, sorgenti o credenziali. Un identico pacchetto non genera un altro commit.

Un invio riuscito elimina solo la propria cartella temporanea; un errore conserva la transazione e ne mostra il percorso. Riprovare dal menu dopo aver risolto l'errore indicato. Gli script vengono installati in `game/PlayerTools` e inclusi anche nella configurazione del futuro installer completo.

## CSV

Usare **Reimporta correzioni CSV** nel preparatore aggiornato. Modificare `first_name`, `surname`, `birth_date`, `nationality`, `club`, `club_nation`; lasciare intatte le colonne `original_*` e le chiavi. Scrivere `apply` in `action`, oppure `replace_review` per confermare un'identità già in revisione. `skip` esclude la riga. Le righe irrisolte devono mantenere `action` vuota.

Il reimportatore delle correzioni accetta adesso anche `GG/MM/AAAA`, come quello del CSV completo, oltre ad `AAAA-MM-GG`. Le date con slash hanno sempre ordine italiano. Spazi esterni vengono ignorati; date assenti, impossibili o anni abbreviati restano errori. Il messaggio indica il valore rifiutato. Il solo cambio di formato di una data non viene scambiato per una modifica dei dati.

Prima della lettura viene conservata una copia esatta in `PlayerImports/CSVBackup`. Una riga modificata senza action produce un errore esplicito e non avvia la rigenerazione del CSV. Tutte le modifiche del file sono atomiche: un errore conserva la generazione precedente. Il setup aggiorna il preparatore: per queste correzioni usare il suo menu, non il vecchio worker CSV interno al gioco 06.

## Verifiche

- Suite ZIP/CSV nativa con ASan/UBSan, date italiane/ISO, anni bisestili, rifiuto date impossibili, backup e mancata sovrascrittura.
- Invio PowerShell/Git su remote bare locale: parti reali e ricostruzione, conservazione modifiche/staging/file non tracciati, idempotenza, push respinto ed esportazione fallita.
- Compilazione MinGW x64 e setup NSIS; verifica risorse PE, icona, versione e dipendenze di sistema.

Non eseguita una sessione interattiva Windows né un push dei dati privati su GitHub dall'ambiente cloud.
