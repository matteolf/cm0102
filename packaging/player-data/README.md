Catalogo corretto il 1 dicembre 2026: 10.586 giocatori di 386 squadre secondarie ricondotti al club padre. Identità e attributi invariati; audit in `docs/research/2026-12-01-catalog-repair-summary.json`.

# Dati giocatori già elaborati, inclusi nel setup

Il pacchetto corretto della preview 10 è già versionato in
`packaging/player-data-upload/`: manifest v2 e cinque parti da massimo 20 MiB.
Contiene 394.350 profili disponibili, correzioni e provenienza delle fonti.
Non occorre caricare o reimportare i CSV per installarlo su un altro PC.

`tools/players/assemble_ready.py` verifica SHA-256, completezza, nomi e
selettore di generazione, poi ricostruisce il contenuto prima della build.
I dati vengono inclusi dal setup in `game/PlayerData/PlayerImports`:

```
current
catalog-<generazione>.dat
players-<generazione>.bin
```

Solo questa generazione è distribuita. Le copie derivate `new-players.bin` e
`base-updates.bin` non servono al runtime corrente e sono escluse dal pacchetto
v2. I vecchi manifest v1 restano leggibili per compatibilità con gli esportatori
precedenti. Le cache `PreparedDatabases/names-v1-*.bin` sono facoltative.

Non caricare database.csv, correzioni.csv, import.lock, staging, temporanei,
vecchie generazioni, ZIP originali o `.sav`. I file raw superano i limiti di
GitHub: usare le parti compresse invece di aggiungere i grandi `.dat`/`.bin`.
Quando cambia il pacchetto, sostituire manifest e tutte le parti insieme e
rimuovere le parti eccedenti. Non rinominare i file numerati.

L'updater preview 10 sincronizza il pacchetto con il catalogo personale
nell'account Windows corrente. Le correzioni e le eliminazioni locali accettate
hanno precedenza; il database precedente resta disponibile se il commit fallisce.
Con un account amministratore diverso, il gioco completa automaticamente la
sincronizzazione al primo ingresso con l'account effettivo. Nessun file `.sav`
viene modificato o spostato. Le impostazioni restano quelle dell'utente.

L'updater richiede già installato il gioco completo Gold Edition 2.0.
