# Gold historical catalogue

The cumulative catalogue includes 7,722 historical profiles, 141 academy profiles and the [Sortitoutsi wonderkids batch](../wonderkids/README.md). Its base includes the earlier historical packs, the 1902 squads with Joseph William Agar, and the first batch of 500. Batches 2–5 add 500 profiles each. Batch 6 adds 1,461 profiles, including 128 verified profiles held over from batch 5. The batch 6 review assigns 74 players to clubs and registers 34 historical clubs outside competitions.

The [complete Gold Edition 3.1.1 installer](../../downloads/README.md) includes the cumulative catalogue. Each batch directory retains its source references in `players.json`.

## Regenerate from the repository root

```sh
python tools/historical/merge_historical_bundles.py \
  --base packaging/historical-rosters-lot500/EarlyFootballImports \
  --lot packaging/historical-rosters-lot500-2/EarlyFootballImports \
  --lot packaging/historical-rosters-lot500-3/EarlyFootballImports \
  --lot packaging/historical-rosters-lot500-4/EarlyFootballImports \
  --lot packaging/historical-rosters-lot5/EarlyFootballImports \
  --lot packaging/historical-rosters-lot6/EarlyFootballImports \
  --lot packaging/youth-academy/EarlyFootballImports \
  --lot packaging/wonderkids/EarlyFootballImports \
  --output packaging/historical-catalog
```

The manifest records the source generations, final count and SHA-256 hashes. The generator rejects duplicate identities across packs and verifies that each record matches the bytes in its source batch.
