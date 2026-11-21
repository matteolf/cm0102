# Following-year starts: retain the reached season

PR34 review r4506609089 remains valid in main: start_date_valid accepts a
following-year January–June start. Native creation can run across the next season
point, so season_change.c:update_pass advances season_point and runs season
rules before season.c:create_game calls season_change_new_game.

Original 3.9.68 PE checked: create_game calls run-to-start at **0x829fd9 → 0x5cc850**, before returning to the wrapper that invokes new-game rule initialization.

The latter previously reset season_point to season_start_year and invoked the
new-game rule hooks with that older year. season_kind_nation.c:nation_new_game
calls apply_all(year), restoring obsolete transfer windows and foreign limits;
the next eligible update could also run the following season's hooks again.

Keep max(existing season_point, selected start year). Initialize new-game rule
hooks for that reached year. If a later season was reached, skip the original
start year's late-entry replay: those entries already ran during the extended
creation pass. Ordinary starts retain their previous initialization path. No
native function behavior or machine-code patch changes in this fix.

Targeted ASan/UBSan season_part regression covers ordinary 2001, creation state
advanced to 2002 and a 2002 selection advanced to 2003. Assertions cover both the
retained point and the year/count passed into the real coordinator's rule hook.
Existing save-part roundtrips remain covered. Updates-screen test checks the
new release entry and version. No private saved career is distributed.
