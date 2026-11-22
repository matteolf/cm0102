# Gold 2.20: 1,000 additional early footballers

The native bundle contains the 1,837 corrected Gold 2.18 profiles unchanged,
plus exactly 1,000 additional identities checked against the Gold 2.19 modern
and historical packs. `players.json` records birth dates, playing positions,
documented nationality, senior career year intervals and revision-pinned
Wikipedia references. The researched cohort began senior football by 1910.

Abilities are editorial estimates following the existing 2.17 policy, not
historically measured CA/PA. Unverified feet retain the neutral two-foot value.
A source club is assigned only when it uniquely matches a known club; otherwise
the player starts unattached. The recorded source club remains in the JSON for
later research. An unknown retirement is not invented from the last observation.

The add-only installer synchronizer preserves local corrections and deletions.
New people require a new game. No corrections/errors CSV is generated, reopened
or repopulated by these tools or this bundle.

Reproduction: `tools/historical/research_early_additions.py` extracts factual
fields from cached Wikipedia revisions; `build_early_additions.py` selects,
deduplicates and writes the native bundle. Runtime startup reads prepared files,
never the research pages or source ZIPs.
