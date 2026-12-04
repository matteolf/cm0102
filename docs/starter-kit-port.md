# Starter Kit / Nick’s Patcher port

The requested scope includes the Starter Kit settings and miscellaneous Nick’s Patcher patches, alongside the extended rosters, unlimited coaches and U20/U18/U16/U14 teams with competitions and fixtures. Reserve teams must be preserved.

## Current implementation in this working tree

Seven optional switches have checked translation replacements in `tools/recomp/starter.py` and a Starter Kit settings tab:

- Hide non-public bids.
- Disable unprotected contracts.
- Force player retention when creating a new game.
- Remove work permit restrictions.
- Allow January signings under Nick’s Champions League eligibility rule (other registration rules remain).
- Enable first-year season-ticket income.
- Remove automatic under-18 offer rejection (other rejection reasons remain).

These switches default to off. Instruction matching and C syntax have been checked against the original 3.9.68 executable. Gameplay verification remains necessary. This is a partial port, not the full Starter Kit.

## Remaining work

Audit the other launcher settings (year, speed, currency, coloured attributes, substitutions, regen fixes, Tapani regen code, attribute uncapping, foreign player rules, display and loader options) against existing Gold Edition features and port missing behaviour. Binary patch files cannot be applied directly to the rebuilt executable. Conflicting and version-specific patches require individual review.

`research/starter-kit-patch-inventory.json` records every `.patch` file in the upstream MiscPatches archive. It is an inventory, not a list of supported options. Do not expose unsupported switches in the UI or treat combined patch bundles as independent compatible features.

Coach admission, the Staff screen, expanded coach training assignments and player training beyond 50 are implemented in the follow-up described in [extended-training.md](extended-training.md). Windows gameplay verification remains pending. Additional youth teams, age eligibility, competitions, fixtures and persistence still need implementation.

## Where to configure

Open **Gold Edition Options → Starter Kit**, or edit `settings.txt` in the Gold Edition user folder. All seven switches default to `off`; the installer preserves existing settings. Changing the unprotected-contract switch requires restarting the Gold Edition because the original initialises the policy date during startup (`0x524cd0`). Enable player retention and first-year season-ticket income before starting a new game. This does not import a Starter Kit loader INI automatically.

| Setting | Original function / checked instruction |
| --- | --- |
| `starter_hide_private_bids` | `0x8d1130` / `0x8d1493` |
| `starter_disable_unprotected_contracts` | `0x524cd0` / `0x524cd2` |
| `starter_load_all_players` | `0x524d70`, `0x5267c0` / `0x5255ff`, `0x525637`, `0x5269ef` |
| `starter_no_work_permits` | `0x8c7560` / `0x8c75f1` |
| `starter_january_europe` | `0x5832e0` / `0x58334a` |
| `starter_first_year_season_tickets` | `0x59b4c0` / `0x59b581` |
| `starter_youth_offer_fix` | `0x846920` / `0x847ef8` |

Sources: [Patcher.cs](https://github.com/nckstwrt/CM0102Patcher/blob/master/Patcher.cs), `MiscPatches.zip/Misc Patches/{NoWorkPermits,AllowJanuaryTransfersInChampionsLeague,EnableSeasonTicketMoneyOnFirstYear,StopYoungstersAlwaysRejectingOffers}.patch`, and the corresponding original 3.9.68 functions inspected at the addresses above. The existing UEFA qualification wrapper calls the original eligibility method, so its checked instruction remains active.

## Validation

- The options test covers persistence, independent runtime feature mapping, toggling back off, invalid feature IDs and preservation of unrelated settings. Build/run the existing `options_test` CMake target.
- `python tests/starter/check_translation.py original/cm0102.exe --cc gcc` checks all nine original instructions, translates all eight affected functions, validates replacement branch targets and checks the generated C syntax. Requires Capstone, as does the regular build.
- Settings-screen and runtime-switch C syntax checked with warnings treated as errors.
- A Windows game build and gameplay checks for these new switches have not yet been performed. In particular, verify first-season finances, contract protection after restart, work permits and January registration on a disposable new game.

Use the existing Windows build and updater instructions in [extended-rosters-build.md](extended-rosters-build.md) after checking out this PR branch; no paid GitHub Actions execution is required.
