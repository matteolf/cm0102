# Expanded scout membership and assignments

Gold Edition remains 1.0. The `expanded_scouts` setting defaults to on and permits up to 124 scouts for an ordinary club. Turning it off restricts new admissions to seven; it does not discard existing staff or assignments. National team staff retain their native capacities.

## Storage and admission

`scout_slots.c` keeps the original club +0x1b3 seven-pointer cache and reconstructs additional members from canonical staff +0x39 club links and job 9. The existing roster/coach lifecycle freezes and resets these derived vectors around serialization and database changes. Checked sites in `tools/recomp/scout_slots.py` redirect admission, join, leave, retirement, wages and offer-capacity reads. The native seven-entry caller-owned buffers of `database_get_scouts` 0x53cd60 are unchanged.

The club Staff screen includes the complete vector. Assistant has direct Coach assignments and Scout assignments links, independently of the Team views setting. The Scout assignments tab is paginated and opens the native search editor for each scout.

## Search storage

The native SCOUT_MANAGER has 160 PLAYER_SEARCH records: ten per human manager, including three special searches. Preserve these records at their native offsets. When a manager needs an eighth scout, append 16 banks of 117 records, for 2032 total. The native manager reader/writer already serializes its stored record count and iterates that count. The allocation's array cookie is updated so the native destructor visits every object.

Indices 0..126 fit the original signed-byte list index. With three special searches, 124 scout assignments fit. Each extra record has its own owner, criteria, assignment, results and native serialization. A checked change expands PLAYER_SEARCH::set_list_number's valid upper bound from 9 to 126. Legacy saves with 160 records are expanded only when necessary.

SCOUT_MANAGER::sync_scout_lists 0x7f7270 synchronizes complete scout vectors without widening its original seven-entry stack buffer. The native daily loop at 0x7f8bc4 and match loop at 0x7f8cfc use the extended count. Both the match visitation allocation and its random range grow with the loop; the original match/scout algorithms remain responsible for the work.

## Editing an extra scout

SearchEditSession has two inline ten-entry arrays. They must not be indexed by an extended scout number. When the user opens an extra scout from the paginated tab, SCOUT_MANAGER::get_search temporarily maps native editor slot 9 to that extra search. The extra record's list number is temporarily 9. The editor's copy/commit still handles exactly ten records. Closing it restores the record's extended index and removes the mapping. The original seventh scout's search remains in its own original record. Native load normalizes appended records' indices and clears transient editor state.

## Initial database values

`preserve_starting_players` defaults to on. A file database load captures original player rows and staff personality/caps fields immediately before ID resolution. These fields are restored after the file loader and after successful new-game creation. Birth dates, age and date corrections are not restored. The snapshot is discarded after creation and never applied to saved-game loads or normal player development. Existing identities cannot be overwritten by later intake rows.

With this setting, native fake-name replacement, initial attribute shuffling and fictional youth regeneration are bypassed. Historical intake retains its explicit regeneration path. The original regeneration queue still consumes retired entries; the guard leaves their person/player pool data untouched.

## Validation boundaries

Focused native tests cover empty Under menus, stale options, selected leagues, creation/load lifecycle, exact initial values, real versus fictional intake, 124 scout admissions/removals, independent assignments, editor banking, relocation/reload, departing scouts and multiple-manager isolation. Tests execute the original manager archive loops at both 160 and 2032 records with archive transport and individual-search serialization doubles. They do not test ZIP compression or a complete save in the running game. Training tests execute the original formulas with up to 1000 coaches.

The native daily and match-loop tests visit each search once at 10 and 127 lists and verify the expanded visitation allocation. A full new game and classic/widescreen smoke verification require an installed game data folder, which is absent from this workspace. Both smoke commands were attempted with the compiled Windows executable and are blocked on this Linux host by `Exec format error`; Wine is not installed.
