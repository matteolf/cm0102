The catalogue was corrected on 1 December 2026. A total of 10,586 players from 386 secondary teams were reassigned to their parent clubs. Identities and attributes were preserved. See the [audit](../../docs/research/2026-12-01-catalog-repair-summary.json).

# Prepared player data included in Setup

The corrected Preview 10 package is tracked in
`packaging/player-data-upload/`. It consists of a v2 manifest and five parts of
up to 20 MiB each. It contains 394,350 available profiles, corrections and
source provenance. Installing on another PC requires no CSV upload or reimport.

Before the build, `tools/players/assemble_ready.py` verifies the SHA-256
hashes, completeness, filenames and generation selector, then reconstructs
the package. Setup installs the data in `game/PlayerData/PlayerImports`:

```
current
catalog-<generation>.dat
players-<generation>.bin
```

This is the only generation distributed. The current runtime does not need
the derived `new-players.bin` and `base-updates.bin` files, so they are excluded
from the v2 package. Older v1 manifests remain readable for compatibility with
earlier exporters. The `PreparedDatabases/names-v1-*.bin` caches are optional.

Keep `database.csv`, `correzioni.csv`, `import.lock`, staging and temporary
files, old generations, original ZIPs, and `.sav` files out of the upload.
The raw files exceed GitHub's limits. Use the compressed parts for large
`.dat` and `.bin` files. When the package changes, replace the manifest and all
parts together and remove any surplus parts. Keep the numbered filenames.

The Preview 10 updater syncs the package with the current Windows user's
catalogue. Accepted local corrections and deletions take precedence. The
previous database remains available if the update fails to commit. If the
installer runs under a different administrator account, the game completes
the sync on the first launch under the player's account. Saved games and
user settings are preserved.

For current installations, use the [complete Gold Edition 3.1.1 installer](../../downloads/README.md). The Preview 10 updater was released for Gold Edition 2.0.
