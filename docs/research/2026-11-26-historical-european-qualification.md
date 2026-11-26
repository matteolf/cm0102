# Historical European qualification — investigation

Requested behavior: select entrants and their European competition from the preceding completed domestic season, rather than inheriting the original 2001/02 setup. On later seasons, use the results actually produced by the saved game. Initial real-world results must not overwrite subsequent simulated transfers/results.

## Verified causes

* `season_uefa_table.c` starts at 2001. `season_uefa_table_row()` in `season_uefa_lookup.c` returns that first row even for earlier dates. Historical European formats and access lists therefore cannot be inferred from this table.
* `tools/historical/build_worlds.py` maps existing source clubs onto Gold clubs without replacing their last-division/last-position fields. Native competition records are intentionally preserved. Converting player rosters does not reconstruct contemporary domestic results.
* Original collection routine `0x904040`, inspected in `original/cm0102.exe`: reads club last division at `0x904174`, last position at `0x904185`, writes a 12-byte candidate and sorts at `0x9041e4`. At `0x9041ec` it compares seeding year to 2001 and only then calls the file-based first-year override `0x9059e0`. That override opens and parses a file at `0x9059f3–0x905a35`. Reusing that original setup for other dates is not evidence of historical qualification.
* Original history helper `0x4afd80` sorts/bsearches by competition and returns the selected history row's first/second/third clubs (`0x4afe12`, `0x4afe21`, `0x4afe30`). Its arguments have no requested-season field. Qualifier selection therefore needs an explicit completed-edition boundary, not an unrestricted latest-history lookup.
* `early_uefa_holder_seed` currently substitutes a high-reputation club when no continental holder is available before 1965. Reputation is not a preceding-season result and must not stand in for a historical holder.

## Implementation requirements

1. Separate dated access rules (competitions held, association allocations, title-holder rights, entry stages and succession rules) from domestic result evidence.
2. Supply initial standings and cup winners with edition/date provenance. Normalize season labels and calendar-year leagues explicitly. No matching by unqualified club name or blindly subtracting one from every history label.
3. A winner, runner-up or third-place history row is not a complete league table. Missing fourth/seventh places cannot be filled with Gold's old positions or reputation and described as historical results.
4. Apply previous-division/position corrections before native collection. Resolve saved-game results before any initial real-world seed on subsequent seasons. Deduplicate cross-cup entrants and apply that edition's domestic-cup succession rules.
5. Gate Cup Winners' Cup, Champions' Cup/League, UEFA Cup/Europa and other competitions independently; historical access differs from the modern allocation. Fairs Cup invitations are not universally league-position qualifications.
6. Log edition, source result, club, qualifying reason, destination cup and missing/ambiguous evidence. Avoid inventing entrants on missing data.

## Confirmed policy

The user requires the historical competition calendar throughout the career: only competitions actually held in 1954, appearance of those introduced in 1955, and subsequent rule changes in their real editions. This also requires historical formats, obsolete competitions and contemporary association access, not only changed participant names. Initial 1988 entrants must match the real corresponding edition; later qualification follows simulated results.

Transfer histories determine affiliation only at the exact selected start date. Future historical transfers are not scheduled automatically; the game creates subsequent transactions.

`packaging/historical-europe/entrants-research.json` contains offline participant research for the two editions surrounding 1988. It explicitly has runtime_ready=false: source-label identity resolution, the complete historical formats and the engine integration remain pending. This research file is not installed by the career-data correction.
