# Historical start-date integration — not released

The released baseline is Gold 2.15 (tag v2.0.15, PR #87). This branch retains
unfinished date-picker and historical-loader work. Do not distribute this
branch as complete historical gameplay.

Implemented here: remove the season/changing-rules menu row; choose the year
with day/month in the 1900–2026 picker before the native database load; retain
the saved changing-rules preference; preserve historical DOBs instead of moving
the entire source by the selected year; recognize five historical fingerprints.
Previously exercised unit checks cover start-date parsing/clamping, setup
preferences and database extraction. These do not establish playable careers.

Blocking evidence: native-key-audit.json records 455 missing native keys in
1965/66, 476 in 1970/71 and 455 in 1984/85. A real 1970 native setup probe stopped
at index.cpp 5809. Raw IDs differ from the original engine's IDs; replacing
missing references with equally numbered original rows is invalid. The 1993
and 1998 key checks pass, but temporal and full-creation checks are still needed.

Next integration work:

- Build compatible historical snapshots, explicitly deciding whether competition
  formats remain Gold's or are reconstructed per epoch. Preserve all engine keys.
- Resolve historical staff/player roles as one person with separate playing and
  staff career boundaries. Source 1970 has no non-player profiles.
- Correct documented DOB anomalies (e.g. Maldera, Ancelotti, future Gerrard
  filler) before admission. Do not apply an archive-name-derived global shift.
- Apply verified completed careers; the last source observation is not a
  retirement date. Unknown retirement evidence cannot be invented.
- Include referenced historical tactics/configuration files coherently; bound
  optional extraction totals and reject case-insensitive duplicate names.
- Fix the nearest-source modern fallback: a 2026 start with a 2025 snapshot must
  not move real DOBs forward one year.
- Run targeted temporal/identity checks and one real native creation per
  compatible source before enabling runtime_enabled in the package manifest.

A private research index currently contains 3,708,513 canonical observations
from 27 modern sources, with name/country/DOB, player/non-player profiles and
playing-history observations. It is not shipped. It can support source matching,
but cannot on its own establish every retired coach's last playing year.

The five database archives and Legends source are already preserved on main.
25 reviewed Legends and the Pato correction are in the 2.15 installer. The
remaining 1,931 Legends candidates and uncertain Nasazzi DOB remain explicit
research cases; they are not silently admitted with fabricated dates.

The separate January 5 dispatch-table crash still needs the affected save
immediately before that day. The older October save did not reproduce it.
