# Gold 2.5.2 — recorded career end, no maximum admission age

Supersedes the maximum-age admission rule introduced in 2.5.1. New-career insertion, background recovery and historical world filtering use recorded playing-career end dates. A recorded end year of 1912 allows admission during 1912 and rejects admission from 1913. Four-digit birth years remain unchanged; no end year is invented from age when career end is unknown. The existing minimum appearance age of 12 remains.

The closed-career lookup now also includes the 338-player early-football 1900–1910 package, which was absent from the lookup generator. Its documented closed intervals supply end dates even where the separate playing_end_year field is zero.

The catalogue's explicit career end / last evidenced playing year and exact-identity documented retirement lookup remain the temporal admission sources. Existing saved actors retain the game's retirement lifecycle; saved attributes, IDs and transfers are not rewritten. Non-player staff keep their separate sanity checks.

Retains all historical squad fixes from 2.5.1. Install over complete Gold 2.5 or the 2.5.1 update. New initial squads require a new career. No CSV or prepared database regeneration.

Validation: two focused native harnesses cover the 1912/1913 boundary, last-evidenced-year encoding, unknown end dates and admission of an older actor whose recorded career remains active. Windows x64 cross-build and NSIS packaging; no interactive Windows test.
