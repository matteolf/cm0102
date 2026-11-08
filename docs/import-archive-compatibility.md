# Additional database ZIP compatibility

Based on main 9077650221ef7a18dcca7cf89789022565d35c99, including merged PR #31. This change adds import compatibility; it retains that branch's preparation cache, original initializer/conversion, Under and staff screens.

The importer already handles database folders inside ZIPs, case-insensitive names, and both 157-byte legacy staff and 110-byte newer staff records. The reported rejection came from exact content signatures missing from the authoritative database catalogue, rather than the ZIP folder name.

`tools/intake/import_sources.json` holds additional **import-only** signatures. `tools/intake/make_sources.py` generates the C header; Python catalogue construction reads the same JSON. These rows do not add selectable starting seasons or alter season rules. Import remains explicit and persistent; normal startup does not scan these archives.

| Supplied ZIP | Staff format | Date correction | Result |
|---|---:|---:|---|
| Data-3.9.60.zip | 157 bytes | Birth/career +0 years | Additional verified variant of 3.9.60 |
| Original-3.9.68-Database.zip | 157 bytes | +0 years | Existing official signature retained |
| October 2026 Data Update.zip | 110 bytes | Birth/career +25 years | New verified import signature |

The 3.9.60 upload contains 30,150,534 staff.dat bytes, different from the existing 30,814,144-byte signature; both remain supported. Against original 3.9.68, 89,228 of 89,403 uniquely matched name/day birth dates agree on zero shift. October 2026 has 5,737 of 5,956 matches agreeing on +25 years (96.3%). Sample records: Camarda 1983 -> 2008, Messi 1962 -> 1987, Cristiano Ronaldo 1960 -> 1985. Camarda's first recorded AC Milan season is 1998 -> 2023. Career matching against original data gave 22 matching shifted rows and zero unshifted; the modern career table is uniformly shifted for these import sources, without an old preserved-career bitmap.

The supplied October 2026 ZIP produces 115,212 usable identities and 13,336 requiring review. The importer retains the existing conservative handling of homonyms, missing dates and ambiguous clubs; recognition is not permission to invent missing information. First club comes from recorded career history, with current club as fallback. Existing July/12-year admission rules and player templates are unchanged.

After importing, the UI no longer scans every installed database or appends an unrelated installed-database recognition count. Full verification remains available through the explicit Controlla database button; Prepara database retains its persistent preparation behavior.

Unknown content still requires verified date metadata. A structurally valid but uncatalogued database now reports that distinction and its club/staff file sizes instead of the generic rejection. Renaming an unknown ZIP cannot grant it a date shift. Import progress logs the recognized version, staff record size and applied shifts. Invalid imports do not replace the committed catalogue.

Verification:

- Native synthetic ZIP importer regression suite (ASan/UBSan, leak detection disabled under the traced executor).
- Python catalogue tests, including metadata/header consistency.
- `python3 tests/import/check_uploaded_databases.py <3.9.60.zip> <3.9.68.zip> <October-2026.zip>`: real ZIP import, both record formats, named birth-year/club checks, sorted pack identities/CRC, filename independence, repeated/combined import and unknown-version rollback.
- Windows cross-build and unsigned NSIS update installer. Full interactive game loading remains to be checked on the installed Windows game.
