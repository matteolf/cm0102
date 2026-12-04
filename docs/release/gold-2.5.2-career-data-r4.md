# Gold 2.5.2 — career data revision 4

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Fixes an empty-normalized-club-name lookup which silently rejected sourced biography career corrections. Corrected base and cumulative timelines use dated club affiliations: Van Basten is at Ajax in January 1987 and Milan in January 1988/1989. The cumulative package corrects 413 qualified identity timelines; 66 ambiguous identity timelines are preserved rather than guessed. Counts include aliases, not unique players.

Only affiliations at the selected initial date follow recorded history. Future real-world transfers are not scheduled; subsequent transactions belong to the game. Exact transfer dates take priority where supplied. Sources giving only years still use explicitly estimated January/July season boundaries; they do not establish an exact transfer day.

Install `Gold-Career-Data-2.5.2-r4-x64-Setup.exe` over Gold 2.5.2. It updates only `game/HistoricalCareers/careers.tsv` and its manifest, preserves the first previous TSV as `careers.tsv.before-date-rules-4`, and records the data revision separately. The game executable, saves, player abilities, prepared player packs and CSVs are unchanged. Initial affiliations require a new career.

Validation: focused offline tests for blank-club aliases, genuine ambiguity, exact supplied dates and initial January affiliations in both packages. NSIS installer compilation; no interactive Windows career was run.

Historical European competitions remain under implementation. Separate research data for 1987/88 and 1988/89 have participant counts 32/33/64 and 31/33/64 (Champions' Cup / Cup Winners' Cup / UEFA Cup), source attribution and the PSV bye. These files are marked runtime_ready=false and are NOT installed by this data correction. Competition creation, historical formats, association access, later simulated qualification and pre-1955 competitions are not delivered in this installer.
