# Dati giocatori già elaborati per il pacchetto completo

Struttura copiata nell'installazione in `game/PlayerData/`:

- `PlayerImports/current`: identificativo della generazione.
- `PlayerImports/catalog-<generazione>.dat`: catalogo completo, fonti, correzioni e identità già importate.
- `PlayerImports/players-<generazione>.bin`: dati già elaborati, controllati con CRC.
- `PlayerImports/new-players.bin` e `base-updates.bin`: separazione dei nuovi giocatori dagli aggiornamenti iniziali del database base.
- `PreparedDatabases/names-v1-<chiave>.bin`: tabelle nomi già preparate.

Eseguire prima `game\add from downloaded database.exe` sul PC che contiene gli ZIP. Poi esportare con:

```powershell
powershell -ExecutionPolicy Bypass -File tools/players/export_ready.ps1
```

In alternativa copiare i file della generazione corrente da `%APPDATA%\cm0102\PlayerImports` nella sottocartella omonima e i file da `%APPDATA%\cm0102\PreparedDatabases` nell'altra sottocartella. Non copiare ZIP, `import.lock` o file temporanei. Il catalogo e il pack devono appartenere alla stessa generazione indicata da `current`.

L'installer completo include questa cartella. In assenza di un catalogo personale, il gioco legge questi dati già elaborati. Il preparatore riparte dal catalogo incluso quando l'utente aggiunge ZIP: le identità precedenti restano esistenti e vengono confrontati CA e PA, senza duplicazioni. I dati personali elaborati hanno precedenza sui dati inclusi.

I file sono letti solo per creare una nuova carriera. Le carriere salvate conservano propri ID, valori e compleanni in attesa. Questa cartella è attualmente uno schema: non contiene giocatori moderni generati sul PC dell'utente.

Se i file elaborati superano il limite della repo, distribuisci gli ZIP alleggeriti in `downloads/Seasons` ed esegui la preparazione sul PC dell'utente. Il comando `Pulisci ZIP` del preparatore crea copie in `ZIP-alleggeriti`, conservando originali e sole tabelle necessarie all'importazione dei giocatori. L'esportazione elimina le generazioni obsolete nella destinazione dopo la pubblicazione del nuovo `current`.
