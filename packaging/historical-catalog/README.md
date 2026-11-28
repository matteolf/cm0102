# Catalogo storico Gold

Il catalogo cumulativo contiene 7.863 profili, di cui 7.722 storici e 141 giovani. La base comprende i pacchetti
storici precedenti, le rose del 1902 con Joseph William Agar e il primo
lotto da 500. I lotti 2, 3 e 4 aggiungono 500 profili ciascuno. Il lotto 5
aggiunge 500 profili. Il lotto 6 aggiunge 1.461 profili,
compresi i 128 verificati rimasti fuori dal lotto 5.
Le edizioni complete del setup Windows installano questo catalogo.
La revisione del Lotto 6 assegna 74 giocatori e registra 34 club storici
fuori dalle competizioni.

Gli installer dei lotti dal 2 al 6 distribuiscono solo i profili del
rispettivo lotto. Conservano i profili già importati e mantengono separati i pacchetti
precedenti. Le fonti per ogni profilo sono in `players.json` nella cartella
del relativo lotto.

## Rigenerazione dalla radice della repo

```sh
python tools/historical/merge_historical_bundles.py \
  --base packaging/historical-rosters-lot500/EarlyFootballImports \
  --lot packaging/historical-rosters-lot500-2/EarlyFootballImports \
  --lot packaging/historical-rosters-lot500-3/EarlyFootballImports \
  --lot packaging/historical-rosters-lot500-4/EarlyFootballImports \
  --lot packaging/historical-rosters-lot5/EarlyFootballImports \
  --lot packaging/historical-rosters-lot6/EarlyFootballImports \
  --lot packaging/youth-academy/EarlyFootballImports \
  --output packaging/historical-catalog
```

Il manifesto riporta le generazioni di origine, il conteggio finale e
le impronte SHA-256. Il generatore rifiuta le identità duplicate tra i
pacchetti e verifica che ogni record conservi i byte del lotto di origine.
