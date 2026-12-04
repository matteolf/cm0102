# Regional to national connections

The connector uses the competition records in the career database. The
[Italy profile](../../src/recomp_rt/win/season_pyramid_italy.inc) registers
all 45 senior groups in Gold 3.1. The route from Terza Categoria runs
through Seconda, Prima, Promozione and Eccellenza to Serie D. The Italian
season change pairs Serie C A with Serie D A–C, Serie C B with D–F and
Serie C C with G–I. The runtime generates the Italian groups and seeds
their membership from the 2026/27 catalogues when Italy is selected.

## Add a region or country

1. Prepare one competition record per group and assign its clubs to that
   record. Use the complete database record name in `PYRAMID_GROUP` and give
   each definition a unique key. Set the entry to the country's league
   entry. Prepared groups support 2–24 clubs and use the shared
   home-and-away calendar.
2. Add one `PYRAMID_LINK` per group that promotes to a higher prepared
   group. List the lower key, the upper key and the relegation slot. Give
   the feeders into each upper group consecutive slots starting at zero.
   Each link pairs a direct promotion with a relegation and can add a
   second pair when the play-off and play-out rules apply. Use
   `PYRAMID_RESERVE` for club names that are ineligible for promotion in
   this profile.
3. Register a new country profile in
   [season_pyramid_profiles.inc](../../src/recomp_rt/win/season_pyramid_profiles.inc)
   and call `season_pyramid_exchange` from its promotion chain before
   tables reset. If the national tier takes one champion per feeder,
   pass its national league objects and ordered feeder names to
   `season_pyramid_exchange_champions` after the national tables mark
   their relegated clubs. When any feeder results are unavailable or the
   relegation counts differ, the connector returns control to the
   country's fallback without making the national exchange.

For another Italian region, add the new groups and their routes to the
Italy profile, reusing the existing Serie D records as appropriate. For
another country, use its own database record names and promotion chain.
Country-specific competition formats and quotas belong in that country's
rules.

[Tuscany 2026/27 database and rules](italy/README.md)
