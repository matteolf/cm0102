# Gold 2.5.1 — historical admission and squads

> For a fresh installation or an update, use the [complete Gold Edition 3.1 installer](../../downloads/README.md). The material below documents an earlier release.

Based on main 62491b1 / Gold 2.5. No source database or CSV regeneration.

New player admissions are bounded at age 65, including background missing-player recovery and the historical source overlay. Birth years retain all four digits: 1875 is never rewritten to 1975/1985. The guard does not delete or retire existing saved actors. Rejected admissions log original birth year, current year and calculated age.

Historical initial squads now detach all outgoing actors before placing incoming actors, avoiding order-dependent failures between full clubs. Staff affiliations retain additional members beyond the native 50-ID cache; dynamic rosters recover those links. The native contract initializer 0x4c7560 iterates the staff table (0x4c7648–0x4c7659, staff-link read 0x4c767c, loop 0x4c790f–0x4c7926), rather than using that cache as the universe of staff.

The timeline index stores dated intervals, not one frozen starting-date snapshot. New admissions consult the current date, including after loading a save. Missing/ambiguous destinations and documented career gaps defer admission instead of assigning the catalogue's unrelated original club. Existing saved transfers remain authoritative. The historical world overlay calculates age at the selected start date, including leap-day normalization.

Validation: two focused native harnesses cover a full-club swap in January 1989; centenarian rejection; date-specific background admission from 1970 through 1999; unchanged existing attributes and IDs. A Windows cross-build produces the installer payload; no interactive Windows career was run. Historical data gaps cannot be inferred or repaired by the loader.

Install the 2.5.1 update over complete Gold 2.5. Initial squad corrections require a new career. Existing saves receive admission guards but players already admitted incorrectly are not deleted.
