# Italy and Uruguay, 1900–1910

This cumulative pack added 338 players: 191 Italian, 85 Uruguayan and 62 of other nationalities. It preserved the 3,100 previously published profiles byte for byte. Nationalities refer to the fields in the game database.

Of the new profiles, 316 have documented activity during the decade. The other 22 come from sources consulted during the research. The figures describe the profiles gathered for this pack; historical squad coverage varies by source.

## Using the historical data

The [complete Gold Edition 3.1.1 installer](../../downloads/README.md) includes this data. Start a new career to use the historical player and club records.

The pack retains all 664 previously published team records and adds 61. It creates no leagues. Ambiguous club matches remain unresolved. The update preserves local corrections and leaves the error CSV in place.

## Sources and limitations

`profiles.json` contains the combined selection with biography revisions and source URLs. The Italian research used seasonal squad lists and biographies. The Uruguayan sources include the official AUF registry and Nacional's Atilio archive. Research files record conflicting dates and people with identical names. Unresolved conflicts between primary sources were excluded. Existing profiles with different dates were preserved without duplication.

Abilities are editorial estimates following the same policy as the preceding pack. The game decides when players retire if no retirement date is documented. Year-only career records use estimated boundaries: January for Uruguay and for Italy before 1909, and July for the remaining seasons.

## Reproduction and verification

Run `python tools/historical/build_italian_1900.py` from the repository root after rebuilding the 1965/66 historical pack and the 2.20 timeline. Git ignores the expanded plain-text timeline, which is distributed in compressed form. The original source archives are unnecessary for installation.

The checks cover size, CRC, unique IDs, and preservation of the 3,100 earlier profiles and 664 teams. The original pack verification did not include gameplay tests.

## Ratings revision in Gold 2.23

The revision replaced the uniform CA/PA values of 126/132 for the 338 new profiles with 63 documented pairs. CA ranges from 94 to 178 and PA from 112 to 188. See [rating-review.json](rating-review.json) and the [Gold 2.23 release notes](../../docs/release/gold-2.23.md) for sources and limitations. Gold Edition 3.1 includes the revised ratings and preserves local corrections.
