# Extended staff, training and default display settings

This change follows the extended rosters and the first seven Nick’s Patcher switches. It addresses the reported training-editor flicker and incorrect group counts beyond 50, adds coaching assignments beyond the original five coaches, and adds the requested default display preferences.

## Using the changes

- **Bosman Edition Options → Starter Kit → Full screen** defaults to On. The SDL window opens at the current monitor’s desktop resolution; its previous saved window/full-screen flag does not override this choice. Turning it Off returns to a window. The existing full-screen shortcut also saves this preference. The internal Classic/Widescreen game layout remains controlled by Display mode and scales to the monitor.
- **Three-column squads** also defaults to On. The club squad tab shows three adjacent lists of names with pages, profile links and team-selection buttons. The original roster query still supplies the filters and ordering, and the original Assistant/Filter controls remain. Turning this option Off restores the original detailed table, including its attribute/statistic columns. This is a compact list mode, not three additional statistic columns.
- **Assistant → Team views → Coach assignments** lists all eligible coaches and the assistant, in pages of twelve. Each person has five assignment toggles. The original training window still edits its original six records; changes there are reconciled with the extended assignments.
- Player assignments stay in the original per-player training table and its normal save data. Extra coach masks are saved as stable club/staff IDs in a checksummed suffix of the Bosman season part. Opening these saves with an older Bosman build is not supported; the new build is needed to interpret the suffix.

## Original code inspected

| Original function / instruction | Change |
| --- | --- |
| `0x53b9a0`, `0x53bd10`, `0x53c190` | Dynamic coach admission, joining and leaving for jobs 8 and 15; dates, role changes and player/coach effects remain in the original. |
| `0x8cd450:0x8cda2f`, `0x84a020:0x84a200` | Remove real-club coach capacity rejection; retain the separate scout, physio and assistant checks and AI preferred sizes. |
| `0x598370:0x59844c` | Include all coaches in the contract wage-total loop, whose counter and accumulator are already 32-bit. |
| `0x690890`, `0x7aaeb0` | Direct detachment also removes entries beyond the five-slot cache. |
| `0x460590:0x4616fa` | Replace the Staff screen’s 21-entry query buffer with a full-width list, preserving its original sort and row renderer. |
| `0x600e90` | Fallback assistant search also considers additional coaches, keeping the original signed reputation comparison. |
| `0x8b3410`, `0x8b0b40`, `0x8b0dc0` | Training-editor import, assignment and commit use a separate player vector. The original embedded 250-byte buffer remains intact, protecting the schedules immediately after it at `+0xfa`. |
| `0x8b5000`, `0x8b5a10:0x8b5da0` | Full player lists and 32-bit group counts replace the fixed-50 loop and signed-byte display count. |
| `0x8b1750` | Inspected: daily training works on one player at a time; expanded commit still calls the original setter `0x8b2250` for each player, including its original pending-training flush. |
| `0x8b2880`, `0x8b23b0`, `0x8b41d0` | Additional coach assignments use the original category formulas and workload penalties. The original six records and five physical cache pointers are restored after every evaluation batch, including unwind returns. |
| `0x456900:0x4599ee`, `0x45cafb` | Three-list rendering runs after the original sorted/filtered roster query and returns to the original list cleanup and scroll-state code. Original position/penalty selection IDs and profile links are retained. |

For more than six contributing coaches, the aggregate rating extends the original final denominator increment by 0.15 for each additional coach. The first six denominator values remain the original float values. Counts and sums are widened; the result is bounded to the positive signed-word range expected by the original caller. This is an explicit extension of the original balancing rule, which had no definition above six.

The five club cache slots and ordinary club record size do not change. Full coaching membership is reconstructed from staff club/job links after load. The database-free wrapper (`0x528080`) releases derived coach state and guest editor vectors before the original frees its tables, preserving any ID-based masks already read from the next save. National sides retain their original five-coach capacity. Some secondary AI/staff-interaction helpers still operate on the compatibility cache; this is not a claim that every legacy staff routine has been rewritten. Additional youth teams/leagues and the remaining Nick patches are outside this change and still outstanding.

## Validation completed

- Actual translated join/leave/admission routines: 1,000 players and 1,000 coaches, mixed player/coach roles, adjacent-field guards, national capacity, reload reconstruction, freeze nesting and CPU preservation.
- Original translated training query, setter and commit: full lists/counts and assignments for 50, 51, 127, 128, 255, 256 and 1,000 players; schedule guard bytes survive, and canonical assignments reconstruct on reopen.
- Original translated coach formulas: assignments and rating contributions through 1,000 coaches, including the sixth coach without an assistant, changed legacy assignments, persistence, cache turnover and restoration on unwind. Club lookup, transport and raw-attribute lookup are test doubles.
- Staff screen list: 1,009 staff across a club and affiliate, no write beyond a bounded caller buffer.
- Three-list renderer with widget/lookup doubles: every profile appears exactly once across pages through 1,000 players; all player-training refreshes run; a held page click is consumed once.
- Original staff record serializer: mixed coach/player/coach jobs through 1,000 records on raw and archive-call paths, with short-I/O rejection. This is not a full save/archive test.
- Complete season-part regression tests, including 1,000 coach masks with forms 2/3/4, caps/goals preservation, exact size guards, round trips and checksum corruption rejection.
- Checked translation: all 43 coach sites and 10 training/squad sites match the original 3.9.68; the affected original functions produce valid C. Settings persistence/default tests pass. The existing options test retains GCC warnings about temporary path suffix lengths.

The complete recompiler pipeline with every runtime source and 128 shards also completes successfully (11,747 translated functions), including the callback byte/entry audit. The extended-training and squad modules are included in that audit.

AddressSanitizer and UndefinedBehaviorSanitizer were used for the executable fixtures. **A full Windows build, visual inspection, actual full-screen/monitor switching and complete in-game save/load verification have not been performed here.** In particular, confirm manual squad selection, penalty ordering and the reported flicker in the Windows game.

## Reproduce

Use the original executable already required by the project and Capstone from the usual build environment:

```sh
python tests/roster/check_original_mutations.py --exe original/cm0102.exe --out build-coach-check
python tests/roster/check_coach_translation.py original/cm0102.exe --cc gcc
python tests/training/check_training_players.py original/cm0102.exe
python tests/training/check_training_coaches.py original/cm0102.exe
python tests/training/check_training_translation.py original/cm0102.exe --cc gcc
```

The ordinary CMake tests include `options_test`, `roster_slots_test`, `squad_three_test` and `season_part_test`. Recompile and create the Windows updater with the existing [manual build instructions](extended-rosters-build.md); GitHub Actions is not required.
