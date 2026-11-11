# Squad lists, profile trends and November 10 updater

The attached Gold-diagnostic.log contains loading and a short 3 July 2001 turn.
It has no June update timings or occurrences of Database.cpp 13126 and
human_manager.cpp 2826. Those exact pauses and errors remain unreproduced.

## Binary squad conventions

Original open_club_squad_screen 0x453d60 and squad list 0x4841d0 use 0 for first
team and 1 for reserves. Extended assignments use CLUB_FIRST=0 and
CLUB_RESERVES=1 too. The extended roster filter and picker previously reversed
the mapping. The native-screen launcher also passed 0 for reserves and 1 for
first team. These paths now agree with the original.

Do not confuse the two native contract queries: get_squad_placement 0x4cbb60
returns 1 reserves / 2 first team, but get_squad_flags_for_club 0x4cc130 returns
1 first team / 2 reserves (0x4cc2a7..0x4cc2b8). The Actions move and extended
assignment UI use the latter and previously reversed it. Original contract
movement, including paired B sides, still runs at 0x4cbd20.

The first and reserve items at 0x75eb3c/0x75ebb7 now use short localized squad
labels in the original manager popup. Under entries keep their original menu
integration. Profile headers for explicitly assigned players show the current
effective category, including automatic promotion by age. This updates native
heading widgets through ScreenManager::set_text, not a replacement profile.

## Training memory and arrows

Original training construction 0x8b3c50 allocates PLAYER_N * 6 bytes at
manager+0x651d. It does not reserve spare player rows. Historical admission grew
the separate statistics table but not this allocation. Training and the original
profile training update 0x87a720 subsequently index it by appended player ID.
Admission now grows it before publishing a new ID, preserving all existing
six-byte records. New rows follow original defaults at 0x8b3d15/0x8b3d1b (6 for
keepers, 1 for outfield players). Load-time checks also grow a short allocation.
This prevents a concrete out-of-bounds access; it does not reconstruct earlier
attribute damage or prove the origin of the supplied screenshots' errors.

Profile arrows use TRAINING_MANAGER::get_training_attribute_change 0x8b37c0,
exactly as the original training display does at 0x8b8184. Green up / red down
indicate its stored training contribution, not lifetime development or a
comparison with raw database bytes. The call retains the player's 70 bytes,
six training bytes and CPU/FPU state; masked and unchanging values have no
arrow. Arrows are drawn into the native surface within their value widgets,
so screen dumps and both display modes use the same rendering. The standard
attribute numbers, masking and colors remain native. Added group/hidden labels
and youth-table headings now follow Italian when Language::current at
0x66f4d0 (global 0x9eb2dc) is Italian, with English fallback.

## Substitutes and manager eligibility

The user accepted nine named substitutes and five changes after clarification.
The native engine and fixture match archives store twenty players per side,
so this retains the existing ABI. New fixture packing and upcoming fixture
queries, including loaded careers, apply the low-byte rule 0x59 at fixture+0x4d.
Dates are at +0x28 year / +0x2a day; past fixtures are excluded from query
updates. The engine entry also applies the rule before initialization.
The existing pick-rotation wrapper remains in place when fixture lists are
adjusted; LLIST order and its traversal cursor are unchanged.

The manage-any-team instruction changes follow the public NickPatcher
`manageanyteam` eligibility at 0x482a74, 0x482c9e and 0x5448ab. The checked
translation preserves ordinary behavior with the option off. It permits
background-league eligibility; it does not construct competitions absent from
the world. Both switches are visible on the Starter Kit options page and
default on in this requested updater.

Source: https://github.com/nckstwrt/CM0102Patcher/blob/master/Patcher.cs

## Intake and B/C clubs

Club matching remains exact: a catalogue B or C club that exists in the loaded
world is its own placement destination. There is no suffix guess or invented
transfer to a parent. After native placement the importer asks the original
reserve-side policy 0x542740 when the fallback category would be reserves.
If it reports no reserves and no configured playable Under category was chosen,
the player is assigned to that club's first team. This handles countries with
separate B sides without creating nonexistent reserves. Unmapped/trimmed clubs
remain unresolved. Actual Spanish and Portuguese career play-throughs have
not been performed in this environment.

## UI and focused verification

Youth tables use native label headers and font 2, a rank column, clickable club
names and centered numeric columns with the current club highlighted. Fixtures
use the same font and localized field/result labels. The original club frame,
tabs, scrolling and first/reserve screens remain in use.

As requested, verification is limited to the changed paths and the updater
build: extended-roster membership and training-growth/intake regressions ran
with ASan/UBSan. No complete test suite or user-career replay was run. The
Windows program and update packaging are built separately below; interactive
Windows installation and screenshot parity require verification on Windows.
