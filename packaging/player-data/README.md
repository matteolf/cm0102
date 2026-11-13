# Dati giocatori gia elaborati, inclusi nel setup

## Procedura consigliata: file da 20 MB per GitHub

1. Sul PC con i dati importati eseguire **Compatta pacchetto giocatori**, attendere la fine, quindi chiudere gioco e preparatore.
2. Scaricare `downloads/Gold-Esporta-Dati-Repo.zip`, estrarre tutto e avviare `Esporta-dati-per-GitHub.cmd`.
3. Sul Desktop viene creata `player-data-upload`. Caricare **tutto il suo contenuto** nella repo `matteolf/cm0102`, cartella **`packaging/player-data-upload/`**, preferibilmente su `main`.
4. Caricare `manifest.json` e TUTTE le parti `players-data.zip.part-0001`, `...0002`, ecc. Non rinominarle. Ogni parte e al massimo 20 MB, per permettere il caricamento da browser senza Git LFS. Il contenuto e compresso; non va importato nuovamente.

In compilazione il setup completo e l'updater corrente ricompongono le parti, verificano SHA-256, controllano nomi e generazione, quindi includono i file ricostruiti in `game/PlayerData/`. Una parte mancante o incoerente interrompe la creazione del setup. Il codice dell'esportatore PowerShell e incluso nel piccolo ZIP, senza programmi binari da eseguire.

Le parti vanno nella repo; **non** nella cartella del gioco del nuovo PC. Il setup installa i dati ricomposti, non le parti. Per aggiornare il pacchetto, sostituire manifest e parti con la nuova esportazione ed eliminare le vecchie parti eccedenti. Non includere cataloghi vecchi o file di partita.

## Alternativa: file non suddivisi

Se si usa Git con supporto per file grandi, caricare direttamente:

```
packaging/player-data/
  PlayerImports/
    current
    catalog-<generazione>.dat
    players-<generazione>.bin
    new-players.bin
    base-updates.bin
  PreparedDatabases/
    names-v1-*.bin
```

I file di origine sono in `%APPDATA%\cm0102\PlayerImports` e `%APPDATA%\cm0102\PreparedDatabases`. Aprire `current` come testo: i 16 caratteri indicano quale coppia catalog/players copiare. Le tabelle `names-v1-*.bin` sono facoltative, ma evitano di ricostruire i nomi sul nuovo PC. Le correzioni e le cancellazioni applicate sono gia nel catalogo; i CSV non servono al gioco.

Il browser di GitHub non accetta singoli file oltre 25 MiB, e il normale Git rifiuta file oltre 100 MiB: con dati grandi usare la procedura consigliata in parti. Non caricare `database.csv`, `correzioni.csv`, `import.lock`, `staging`, `.tmp`, generazioni precedenti, ZIP originali o `.sav`.

Se nella repo e presente `packaging/player-data-upload/manifest.json`, le parti sono la fonte usata in compilazione. Per passare ai file non suddivisi, rimuovere prima manifest e parti.

## Sul nuovo PC

Il setup installa in `<cartella Gold Edition>\game\PlayerData\PlayerImports` e `...\PreparedDatabases`. Non occorre copiare nulla a mano o reimportare gli ZIP. Il gioco usa il pacchetto per creare nuove carriere. Un catalogo personale gia presente sul nuovo PC mantiene la precedenza: il setup non lo sovrascrive e non tocca i salvataggi. Un aggiornamento non sostituisce l'installazione completa necessaria su un PC senza il gioco.

Questa cartella nella repo non contiene ancora il catalogo privato dell'utente: il setup con quei dati potra essere compilato dopo il loro caricamento.
