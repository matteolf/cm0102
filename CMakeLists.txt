cmake_minimum_required(VERSION 3.20)
project(cm0102-mac VERSION 3.3.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CM0102_DISPLAY_VERSION "${PROJECT_VERSION}")

find_package(SDL2 REQUIRED)
if(NOT WIN32)
    find_package(Threads REQUIRED)
endif()

add_executable(cm0102
    src/main.c
    src/demo.c
    src/si/display.c
    src/si/os_compat.c
    src/si/sound.c
    src/si/input.c
    src/si/rgn_loader.c
    src/si/gui_utils.c
    src/si/gui_glyphs.c
    src/si/gui_font.c
    src/si/gui_text.c
    src/si/guio.c
    src/si/area.c
    src/si/scrman.c
    src/si/screen_stack.c
    src/si/scrman_input.c
    src/si/langlib.c
    src/si/gui_menu.c
    src/si/progress_box.c
    src/si/utils.c
    src/si/date.c
    src/si/exe_image.c
    src/si/random.c
    src/cm3/background.c
    src/cm3/menubar.c
    src/cm3/file_screens.c
    src/cm3/setup.c
    src/cm3/database.c
    src/cm3/database_links.c
    src/cm3/key_index.c
    src/cm3/key_ids_table.c
    src/cm3/key_nation.c
)

target_include_directories(cm0102 PRIVATE include ${SDL2_INCLUDE_DIRS})
target_link_libraries(cm0102 PRIVATE ${SDL2_LIBRARIES})

# Runs functions of the port for the differential test in tests/diff.
add_executable(port_driver
    tests/diff/port_driver.c
    tests/diff/port_scene.c
    tests/diff/port_stack.c
    tests/diff/port_helpers.c
    tests/diff/port_start.c
    tests/diff/port_leagues.c
    tests/diff/port_progress.c
    tests/diff/port_scroll.c
    tests/diff/port_select.c
    tests/diff/port_dates.c
    tests/diff/port_entry.c
    tests/diff/port_database.c
    src/si/display.c
    src/si/rgn_loader.c
    src/si/gui_utils.c
    src/si/gui_glyphs.c
    src/si/gui_font.c
    src/si/gui_text.c
    src/si/os_compat.c
    src/si/guio.c
    src/si/input.c
    src/si/area.c
    src/si/scrman.c
    src/si/screen_stack.c
    src/si/scrman_input.c
    src/si/langlib.c
    src/si/gui_menu.c
    src/si/progress_box.c
    src/si/utils.c
    src/si/date.c
    src/si/exe_image.c
    src/si/random.c
    src/cm3/background.c
    src/cm3/menubar.c
    src/cm3/file_screens.c
    src/cm3/setup.c
    src/cm3/database.c
    src/cm3/database_links.c
    src/cm3/key_index.c
    src/cm3/key_ids_table.c
    src/cm3/key_nation.c
)
target_include_directories(port_driver PRIVATE include ${SDL2_INCLUDE_DIRS})
target_link_libraries(port_driver PRIVATE ${SDL2_LIBRARIES})

if(APPLE)
    set_target_properties(cm0102 PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "Championship Manager 01/02"
        MACOSX_BUNDLE_GUI_IDENTIFIER "uk.co.sigames.cm0102"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    )
endif()

# Test of the settings file reader of the recompiled game: ctest, or build and run options_test.
if(NOT WIN32)
    enable_testing()
    # Dynamic club roster storage and its runtime integration.
    add_executable(roster_test tests/roster/test_roster.c src/recomp_rt/roster.c)
    target_include_directories(roster_test PRIVATE src/recomp_rt)
    add_test(NAME roster COMMAND roster_test)
    add_executable(roster_game_test tests/roster/test_roster_game.c
        src/recomp_rt/roster.c src/recomp_rt/roster_game.c src/recomp_rt/win/roster_shadow.c)
    target_include_directories(roster_game_test PRIVATE src/recomp_rt)
    add_test(NAME roster_game COMMAND roster_game_test)
    add_executable(roster_rebuild_test tests/roster/test_roster_rebuild.c src/recomp_rt/roster_rebuild.c)
    target_include_directories(roster_rebuild_test PRIVATE src/recomp_rt)
    add_test(NAME roster_rebuild COMMAND roster_rebuild_test)
    add_executable(roster_slots_test tests/roster/test_roster_slots.c
        src/recomp_rt/win/roster_slots.c src/recomp_rt/win/coach_slots.c src/recomp_rt/win/scout_slots.c src/recomp_rt/roster_rebuild.c)
    target_include_directories(roster_slots_test PRIVATE src/recomp_rt)
    add_test(NAME roster_slots COMMAND roster_slots_test)
    add_executable(roster_screen_test tests/roster/test_roster_screen.c src/recomp_rt/win/roster_screen.c src/recomp_rt/win/club_teams.c)
    target_include_directories(roster_screen_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME roster_screen COMMAND roster_screen_test)
    add_executable(roster_lifecycle_test tests/roster/test_roster_lifecycle.c src/recomp_rt/win/roster_lifecycle.c)
    target_include_directories(roster_lifecycle_test PRIVATE src/recomp_rt)
    add_test(NAME roster_lifecycle COMMAND roster_lifecycle_test)
    add_executable(role_editor_test tests/picker/test_role_editor.c src/recomp_rt/win/role_editor.c src/recomp_rt/win/role_editor_native.c)
    target_include_directories(role_editor_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME role_editor COMMAND role_editor_test)
    add_executable(dynamic_picker_test tests/picker/test_dynamic_picker.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/role_editor.c)
    target_include_directories(dynamic_picker_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME dynamic_picker COMMAND dynamic_picker_test)
    add_executable(team_picker_test tests/picker/test_team_picker.c src/recomp_rt/win/team_picker.c src/recomp_rt/win/playable_divisions.c)
    target_include_directories(team_picker_test PRIVATE src/recomp_rt)
    add_test(NAME team_picker COMMAND team_picker_test)
    add_executable(prospect_arrivals_test tests/teams/test_prospect_arrivals.c
        src/recomp_rt/win/prospect_arrivals.c src/recomp_rt/win/youth_runtime.c src/recomp_rt/win/club_teams.c)
    target_include_directories(prospect_arrivals_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(prospect_arrivals_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(prospect_arrivals_test PRIVATE -Wl,-dead_strip)
    else()
        target_link_options(prospect_arrivals_test PRIVATE -Wl,--gc-sections)
    endif()
    add_test(NAME prospect_arrivals COMMAND prospect_arrivals_test)
    add_executable(shirt_numbers_test tests/match/test_shirt_numbers.c src/recomp_rt/win/shirt_numbers.c src/recomp_rt/win/club_teams.c)
    target_include_directories(shirt_numbers_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME shirt_numbers COMMAND shirt_numbers_test)
    add_executable(match_preferences_test tests/match/test_match_preferences.c
        src/recomp_rt/win/commentary.c src/recomp_rt/win/modern_subs.c
        src/recomp_rt/win/options.c src/recomp_rt/host/posix.c)
    target_include_directories(match_preferences_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(match_preferences_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(match_preferences_test PRIVATE -Wl,-dead_strip)
    else()
        target_link_options(match_preferences_test PRIVATE -Wl,--gc-sections)
    endif()
    add_test(NAME match_preferences COMMAND match_preferences_test)
    add_executable(options_test tests/options/test_options.c src/recomp_rt/win/options.c
        src/recomp_rt/win/starter_settings.c
        src/recomp_rt/host/posix.c)
    target_include_directories(options_test PRIVATE src/recomp_rt/win)
    add_test(NAME options COMMAND options_test)
    add_executable(nicks_test tests/options/test_nicks.c src/recomp_rt/win/options.c
        src/recomp_rt/win/starter_settings.c src/recomp_rt/win/prestige_interest.c src/recomp_rt/win/nicks_runtime.c
        src/recomp_rt/host/posix.c)
    target_include_directories(nicks_test PRIVATE src/recomp_rt/win)
    add_test(NAME nicks_options COMMAND nicks_test)
    add_executable(options_layout_test tests/options/test_options_layout.c)
    target_include_directories(options_layout_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(options_layout_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(options_layout_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(options_layout_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME options_layout COMMAND options_layout_test)
    add_executable(expanded_scouts_test tests/training/test_expanded_scouts.c src/recomp_rt/win/scout_slots.c src/recomp_rt/win/scout_assignments.c)
    target_include_directories(expanded_scouts_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME expanded_scouts COMMAND expanded_scouts_test)
    add_executable(under_menu_test tests/teams/test_under_menu.c src/recomp_rt/win/assistant.c src/recomp_rt/win/club_teams.c)
    target_include_directories(under_menu_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME under_menu COMMAND under_menu_test)
    add_executable(starting_players_test tests/intake/test_starting_players.c src/recomp_rt/win/starting_players.c src/recomp_rt/win/youth_pool.c src/recomp_rt/win/youth_pool_rule.c)
    target_include_directories(starting_players_test PRIVATE src/recomp_rt)
    add_test(NAME starting_players COMMAND starting_players_test)
    add_executable(club_teams_ui_test tests/teams/test_club_teams_ui.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/club_teams_ui.c)
    target_include_directories(club_teams_ui_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME club_teams_ui COMMAND club_teams_ui_test)
    add_executable(manager_teams_test tests/teams/test_manager_teams.c src/recomp_rt/win/manager_teams.c src/recomp_rt/win/club_teams.c)
    target_include_directories(manager_teams_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME manager_teams COMMAND manager_teams_test)
    add_executable(youth_matches_test tests/teams/test_youth_matches.c
        src/recomp_rt/win/youth_matches.c src/recomp_rt/win/youth_runtime.c
        src/recomp_rt/win/youth_leagues.c src/recomp_rt/win/youth_tactics.c
        src/recomp_rt/win/club_teams.c src/recomp_rt/win/roster_selection.c)
    target_include_directories(youth_matches_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME youth_matches COMMAND youth_matches_test)
    add_executable(match_team_hook_test tests/teams/test_match_team_hook.c
        src/recomp_rt/win/season_records.c src/recomp_rt/win/youth_matches.c)
    target_include_directories(match_team_hook_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(match_team_hook_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(match_team_hook_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(match_team_hook_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME match_team_hook COMMAND match_team_hook_test)
    add_executable(retirement_slots_test tests/intake/test_retirement_slots.c src/recomp_rt/win/historical_capacity.c)
    target_include_directories(retirement_slots_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME retirement_slots COMMAND retirement_slots_test)
    add_executable(attribute_audit_test tests/diagnostics/test_attribute_audit.c src/recomp_rt/win/attribute_audit.c)
    target_include_directories(attribute_audit_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME attribute_audit COMMAND attribute_audit_test)
    add_executable(day_diagnostics_test tests/diagnostics/test_day_diagnostics.c src/recomp_rt/win/day_diagnostics.c)
    target_include_directories(day_diagnostics_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME day_diagnostics COMMAND day_diagnostics_test)
    add_executable(diagnostics_test tests/host/test_diagnostics.c src/recomp_rt/host/posix.c)
    target_include_directories(diagnostics_test PRIVATE src/recomp_rt)
    target_compile_definitions(diagnostics_test PRIVATE GOLD_DIAGNOSTIC_LOG=1)
    add_test(NAME diagnostics COMMAND diagnostics_test)
    add_test(NAME fatal_diagnostic_log COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/host/check_fatal_log.py")
    set_tests_properties(fatal_diagnostic_log PROPERTIES ENVIRONMENT "CC=${CMAKE_C_COMPILER}")
    add_test(NAME loading_progress COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/diagnostics/test_loading_progress.py")
    add_executable(player_actions_test tests/teams/test_player_actions.c
        src/recomp_rt/win/player_actions.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/display.c src/recomp_rt/win/role_editor.c)
    target_include_directories(player_actions_test PRIVATE src/recomp_rt src/recomp_rt/win ${SDL2_INCLUDE_DIRS})
    target_compile_options(player_actions_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(player_actions_test PRIVATE -Wl,-dead_strip)
    else()
        target_link_options(player_actions_test PRIVATE -Wl,--gc-sections)
    endif()
    add_test(NAME player_actions COMMAND player_actions_test)
    add_executable(player_market_test tests/transfers/test_player_market.c src/recomp_rt/win/club_teams.c)
    target_include_directories(player_market_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME player_market COMMAND player_market_test)
    add_executable(youth_club_screen_test tests/teams/test_youth_club_screen.c
        src/recomp_rt/win/youth_club_screen.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/youth_tactics.c src/recomp_rt/win/academy_contracts.c)
    target_include_directories(youth_club_screen_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME youth_club_screen COMMAND youth_club_screen_test)
    add_executable(start_date_test tests/seasons/test_start_date.c
        src/recomp_rt/win/start_date.c src/recomp_rt/win/start_date_screen.c)
    target_include_directories(start_date_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME start_date COMMAND start_date_test)
    add_executable(early_seeding_test tests/seasons/test_early_seeding.c)
    target_include_directories(early_seeding_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(early_seeding_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(early_seeding_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(early_seeding_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME early_seeding COMMAND early_seeding_test)
    add_executable(unaffiliated_clubs_test tests/seasons/test_unaffiliated_clubs.c src/recomp_rt/host/posix.c)
    target_include_directories(unaffiliated_clubs_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(unaffiliated_clubs_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(unaffiliated_clubs_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(unaffiliated_clubs_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME unaffiliated_clubs COMMAND unaffiliated_clubs_test)
    add_executable(historical_super_test tests/seasons/test_historical_super.c )
    target_include_directories(historical_super_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(historical_super_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(historical_super_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(historical_super_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME historical_super COMMAND historical_super_test)
    add_executable(youth_leagues_ui_test tests/teams/test_youth_leagues_ui.c
        src/recomp_rt/win/youth_leagues.c src/recomp_rt/win/youth_leagues_runtime.c
        src/recomp_rt/win/youth_leagues_ui.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/playable_divisions.c)
    target_include_directories(youth_leagues_ui_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME youth_leagues_ui COMMAND youth_leagues_ui_test)
    add_executable(youth_competition_screen_test tests/teams/test_youth_competition_screen.c
        src/recomp_rt/win/youth_competition_screen.c src/recomp_rt/win/youth_leagues_ui.c
        src/recomp_rt/win/youth_leagues.c src/recomp_rt/win/club_teams.c)
    target_include_directories(youth_competition_screen_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME youth_competition_screen COMMAND youth_competition_screen_test)
    add_executable(youth_print_route_test tests/teams/test_youth_print_route.c)
    target_include_directories(youth_print_route_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(youth_print_route_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(youth_print_route_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(youth_print_route_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME youth_print_route COMMAND youth_print_route_test)
    add_executable(youth_leagues_test tests/teams/test_youth_leagues.c src/recomp_rt/win/youth_leagues.c)
    target_include_directories(youth_leagues_test PRIVATE src/recomp_rt/win)
    add_test(NAME youth_leagues COMMAND youth_leagues_test)
    add_executable(youth_runtime_test tests/teams/test_youth_runtime.c
        src/recomp_rt/win/club_teams.c src/recomp_rt/win/youth_tactics.c
        src/recomp_rt/win/youth_runtime.c src/recomp_rt/win/youth_tactics_ui.c src/recomp_rt/win/roster_selection.c)
    target_include_directories(youth_runtime_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME youth_runtime COMMAND youth_runtime_test)
    add_executable(career_club_repair_test tests/import/test_repair_career_clubs.c src/recomp_rt/host/posix.c)
    target_include_directories(career_club_repair_test PRIVATE src/recomp_rt)
    add_test(NAME career_club_repair COMMAND career_club_repair_test)
    add_executable(setup_league_groups_test tests/options/test_setup_league_groups.c src/recomp_rt/win/playable_divisions.c)
    target_include_directories(setup_league_groups_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(setup_league_groups_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(setup_league_groups_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(setup_league_groups_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME setup_league_groups COMMAND setup_league_groups_test)
    add_executable(subteam_preparation_test tests/teams/test_subteam_preparation.c
        src/recomp_rt/win/season_records.c src/recomp_rt/win/club_teams.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c)
    target_include_directories(subteam_preparation_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(subteam_preparation_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(subteam_preparation_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(subteam_preparation_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME subteam_preparation COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/teams/subteam_preparation_run.py" $<TARGET_FILE:subteam_preparation_test>)
    add_executable(club_aliases_test tests/teams/test_club_aliases.c)
    target_include_directories(club_aliases_test PRIVATE src/recomp_rt/win)
    add_test(NAME club_aliases COMMAND club_aliases_test)
    add_executable(club_teams_test tests/teams/test_club_teams.c src/recomp_rt/win/club_teams.c)
    target_include_directories(club_teams_test PRIVATE src/recomp_rt/win)
    add_test(NAME club_teams COMMAND club_teams_test)
    add_executable(squad_three_test tests/training/test_squad_three.c src/recomp_rt/win/squad_three.c)
    target_include_directories(squad_three_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME squad_three COMMAND squad_three_test)

    add_executable(dbfolders_test tests/dbfolders/test_dbfolders.c src/recomp_rt/win/dbfolders.c
        src/recomp_rt/host/posix.c)
    target_include_directories(dbfolders_test PRIVATE src/recomp_rt/win)
    add_test(NAME dbfolders COMMAND dbfolders_test)
    # The Open folder buttons (0.6.1 item 5): host_open_folder starts the file manager with the folder.
    add_executable(host_folder_test tests/host/test_open_folder.c src/recomp_rt/host/posix.c)
    add_test(NAME host_folder COMMAND host_folder_test)
    # Season databases in the download (0.6.0 slice 14): zip reader, SHA-256, recognition, first pick.
    add_executable(seasons_db_test tests/seasons/test_seasons_db.c src/recomp_rt/win/seasons_db.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/win/seasons_table.c src/recomp_rt/win/dbfolders.c
        src/recomp_rt/host/posix.c)
    target_include_directories(seasons_db_test PRIVATE src/recomp_rt/win tests/seasons)
    target_compile_definitions(seasons_db_test PRIVATE
        SIGNATURES_TSV="${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/databases-signatures.tsv")
    target_link_libraries(seasons_db_test PRIVATE Threads::Threads)
    add_test(NAME seasons_db COMMAND seasons_db_test)
    # The heap of the recompiled game: the join of the free blocks at the end of the arena (decision O121).
    add_executable(heap_test tests/recomp/test_heap.c src/recomp_rt/heap.c)
    target_include_directories(heap_test PRIVATE src/recomp_rt)
    add_test(NAME heap COMMAND heap_test)
    # The zone of the heap for the player search (0.6.1, playersearch.c).
    add_executable(heap_zone_test tests/recomp/test_heap_zone.c src/recomp_rt/heap.c)
    target_include_directories(heap_zone_test PRIVATE src/recomp_rt)
    add_test(NAME heap_zone COMMAND heap_zone_test)
    add_test(NAME seasons_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_db_table.py" --check)
    add_test(NAME season_credits COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/check_credits.py")
    # Right ages and dates in every season (0.6.0 slice 11b): the C table matches the date shift tables.
    add_test(NAME season_dates_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_dates_table.py" --check)
    # International competitions (0.6.0 slice 27): the C table of the editions matches the rules table, and
    # the editions and the rules of the code sites.
    add_test(NAME season_intl_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_intl.py" --check)
    add_executable(season_intl_test tests/seasons/test_season_intl.c src/recomp_rt/win/season_intl_rules.c
        src/recomp_rt/win/season_intl_table.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_intl_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_intl COMMAND season_intl_test)
    # World Cup qualifying places with hosts (0.6.2 slice 5, open item 59): 48 teams for every host set.
    add_executable(season_wcq26_places_test tests/seasons/test_season_wcq26_places.c
        src/recomp_rt/win/season_wcq26_places.c)
    target_include_directories(season_wcq26_places_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_wcq26_places COMMAND season_wcq26_places_test)
    # Nations Leagues (0.6.0 slice 28): the C table of the editions and leagues matches the tables, and the
    # ranking, promotion and relegation and play-off path rules.
    add_test(NAME season_nl_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_nl.py" --check)
    add_test(NAME season_uefa_dates_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_uefa_dates.py"
        --check)
    add_executable(season_uefa_dates_test tests/seasons/test_season_uefa_dates.c
        src/recomp_rt/win/season_uefa_dates_table.c src/recomp_rt/win/season_uefa_ko_lookup.c)
    target_include_directories(season_uefa_dates_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa_dates COMMAND season_uefa_dates_test)
    add_executable(season_nl_test tests/seasons/test_season_nl.c src/recomp_rt/win/season_nl_rules.c
        src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_nl_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_nl COMMAND season_nl_test)
    # Domestic cups (0.6.0 slice 21): the round types, the cup table, and the C table matches cup_formats.tsv.
    add_executable(season_cups_test tests/seasons/test_season_cups.c src/recomp_rt/win/season_cups.c
        src/recomp_rt/win/season_cups_table.c)
    target_include_directories(season_cups_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cups COMMAND season_cups_test)
    add_test(NAME season_cups_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_cups_table.py" --check)
    # The rules table reader (0.6.0 slice 12): make the table from the parts, then read it.
    add_executable(season_rules_test tests/seasons/test_season_rules.c src/recomp_rt/win/season_rules.c
        src/recomp_rt/host/posix.c)
    target_include_directories(season_rules_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_rules_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
        --out "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_rules_table PROPERTIES FIXTURES_SETUP rules_table)
    add_test(NAME season_rules COMMAND season_rules_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv"
        "${CMAKE_BINARY_DIR}/seasons")
    set_tests_properties(season_rules PROPERTIES FIXTURES_REQUIRED rules_table)
    # Play-off winners that go up with no play-off of the game (0.6.2 open item 63): Série B from 2025 to 2301.
    add_executable(season_playoff_winners_test tests/seasons/test_season_playoff_winners.c
        src/recomp_rt/win/season_playoff_winners.c src/recomp_rt/win/season_rules.c
        src/recomp_rt/win/season_league_table.c src/recomp_rt/host/posix.c)
    target_include_directories(season_playoff_winners_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_playoff_winners COMMAND season_playoff_winners_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_playoff_winners PROPERTIES FIXTURES_REQUIRED rules_table)
    add_executable(season_pyramid_test tests/seasons/test_season_pyramid.c src/recomp_rt/win/season_pyramid.c)
    target_include_directories(season_pyramid_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME season_pyramid COMMAND season_pyramid_test)
    # Domestic cups that the rules table does not hold in some seasons (0.6.0 slice 21b).
    add_executable(season_cup_breaks_test tests/seasons/test_season_cup_breaks.c
        src/recomp_rt/win/season_cup_breaks.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_cup_breaks_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cup_breaks COMMAND season_cup_breaks_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_cup_breaks PROPERTIES FIXTURES_REQUIRED rules_table)
    # The rest of the domestic cups (0.6.0 slice 21c): four-club super cups, group stages and new cups.
    add_executable(season_cups_more_test tests/seasons/test_season_cups_more.c
        src/recomp_rt/win/season_cups_more.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_cups_more_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cups_more COMMAND season_cups_more_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_cups_more PROPERTIES FIXTURES_REQUIRED rules_table)
    # The new competitions module (slice 21c review): the defs that may need a new record fit MAX_NEW.
    add_test(NAME season_comps_new_records COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/comps_new_records_check.py"
        "${CMAKE_SOURCE_DIR}/src/recomp_rt/win")
    # The names table and the club moves table (0.6.0 slice 15): the tools read every part and stop on a bad row.
    add_test(NAME season_names_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_names.py" --check)
    # 0.6.1 item 2: the abbreviation column of the names table (Select Team shows it).
    add_test(NAME season_names_abbr COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/names_abbr_check.py")
    # 0.6.2 open item 71: after the table each file keeps the names of its last season with a name, to 2301.
    add_executable(season_names_test tests/seasons/test_season_names.c src/recomp_rt/win/season_names.c
        src/recomp_rt/host/posix.c)
    target_include_directories(season_names_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME season_names COMMAND season_names_test "${CMAKE_BINARY_DIR}/seasons/names.tsv" "${CMAKE_BINARY_DIR}/seasons")
    # Future testing step 2: the history checker finds each planted fault of a small fixture save that it writes.
    add_test(NAME season_future_history_check COMMAND python3 -I
        "${CMAKE_SOURCE_DIR}/tests/seasons/future/history_check_test.py")
    add_test(NAME season_clubs_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py" --check)
    # The club ids of the clubs files (O151): each row names a club record of its season's database. The check reads
    # the databases of test-fixtures and skips (code 77) where they are missing.
    add_test(NAME season_club_ids COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/club_ids_check.py")
    set_tests_properties(season_club_ids PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME season_club_records_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_club_records.py" --check)
    # The UEFA formats by season (0.6.0 slice 22): the committed table matches uefa.tsv, and its lookups.
    add_test(NAME season_uefa_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_uefa_table.py" --check)
    add_executable(season_uefa_test tests/seasons/test_season_uefa.c src/recomp_rt/win/season_uefa_table.c
        src/recomp_rt/win/season_uefa_lookup.c)
    target_include_directories(season_uefa_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa COMMAND season_uefa_test)
    # Row A18: the UEFA group and league phase days of every running season against the FIFA days.
    add_executable(season_uefa_days_test tests/seasons/test_season_uefa_days.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c src/recomp_rt/win/season_uefa_table.c
        src/recomp_rt/win/season_uefa_lookup.c src/recomp_rt/win/season_uefa_dates_table.c
        src/recomp_rt/win/season_uefa_ko_lookup.c)
    target_include_directories(season_uefa_days_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa_days COMMAND season_uefa_days_test)
    # The FIFA days after the table (0.6.2 slice 14, fault 16): the same days as the year by year steps, to 2300.
    add_executable(season_fifa_days_test tests/seasons/test_season_fifa_days.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_fifa_days_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_fifa_days COMMAND season_fifa_days_test)
    add_executable(youth_pool_test tests/seasons/test_youth_pool.c src/recomp_rt/win/youth_pool_rule.c)
    target_include_directories(youth_pool_test PRIVATE src/recomp_rt/win)
    add_test(NAME youth_pool COMMAND youth_pool_test)
    # The UEFA league phase draw (0.6.0 slice 25): pots, opponents, nation rules and match days.
    add_executable(season_uefa_league_test tests/seasons/test_season_uefa_league.c
        src/recomp_rt/win/season_uefa_league_draw.c)
    target_include_directories(season_uefa_league_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa_league COMMAND season_uefa_league_test)
    # The real round names (Q370): the committed table matches round-names.tsv, and its lookup.
    add_test(NAME season_round_names_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_round_names.py" --check)
    add_executable(season_round_names_test tests/seasons/test_season_round_names.c
        src/recomp_rt/win/season_round_names.c src/recomp_rt/win/season_round_names_table.c)
    target_include_directories(season_round_names_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_round_names COMMAND season_round_names_test)
    # The state of a Brazilian club (0.6.0 slice 20e, Q600): the committed table matches bra-city-states.tsv, and its
    # lookup.
    add_test(NAME season_bra_states_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_bra_states.py" --check)
    add_executable(season_bra_states_test tests/seasons/test_season_bra_states.c
        src/recomp_rt/win/season_bra_names.c src/recomp_rt/win/season_bra_states_table.c)
    target_include_directories(season_bra_states_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_bra_states COMMAND season_bra_states_test)
    # The zone fill table of the Argentine clubs (O259 net B2, O375): the committed table matches zones.tsv, its lookup,
    # and every club of the second division has a zone record or a row in each start (skips without the databases).
    add_test(NAME season_arg_zones_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_arg_zones.py" --check)
    add_executable(season_arg_zones_test tests/seasons/test_season_arg_zones.c
        src/recomp_rt/win/season_arg_zones.c src/recomp_rt/win/season_arg_zones_table.c)
    target_include_directories(season_arg_zones_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_arg_zones COMMAND season_arg_zones_test)
    add_test(NAME season_arg_zones_check COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/arg_zones_check.py")
    set_tests_properties(season_arg_zones_check PROPERTIES SKIP_RETURN_CODE 77)
    # The substitute rule lookup (0.6.0 slice 17).
    add_executable(season_subs_test tests/seasons/test_season_subs.c src/recomp_rt/win/season_subs_rule.c
        src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_subs_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_subs COMMAND season_subs_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_subs PROPERTIES FIXTURES_REQUIRED rules_table)
    # The club cup editions after the rules table (0.6.2 slice 9a): every year to 2301, the Club World Cup every 4.
    add_executable(season_club_editions_test tests/seasons/test_season_club_editions.c
        src/recomp_rt/win/season_club_editions.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_club_editions_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_club_editions COMMAND season_club_editions_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_club_editions PROPERTIES FIXTURES_REQUIRED rules_table)
    # The whole season part of a save (0.6.1 items 4 and 10): its write keeps inside its size.
    add_executable(season_part_test tests/seasons/test_season_part.c
        src/recomp_rt/win/season_change.c src/recomp_rt/win/academy_state.c src/cm3/key_comp_names.c src/cm3/key_ids_table.c src/recomp_rt/win/youth_leagues.c src/recomp_rt/win/training_assignments.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/youth_tactics.c src/recomp_rt/win/season_friendly_dates.c src/recomp_rt/win/season_years.c
        src/recomp_rt/win/caps_wide.c src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/regen_origin.c src/recomp_rt/win/hidden_search.c src/recomp_rt/win/role_editor.c src/recomp_rt/win/attribute_trends.c src/recomp_rt/win/draw.c src/recomp_rt/win/intake_arrival_news.c src/recomp_rt/win/player_market.c src/recomp_rt/win/playable_divisions.c)
    target_include_directories(season_part_test PRIVATE include src/recomp_rt/win src/recomp_rt src/cm3)
    target_link_libraries(season_part_test PRIVATE m)
    add_test(NAME season_part COMMAND season_part_test)
    add_executable(intake_preference_sort_test tests/intake/test_preference_sort.c src/recomp_rt/win/intake_preference_sort.c src/recomp_rt/win/qsort6.c)
    target_include_directories(intake_preference_sort_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME intake_preference_sort COMMAND intake_preference_sort_test)
    add_executable(intake_identity_alias_test tests/intake/test_identity_aliases.c)
    target_include_directories(intake_identity_alias_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(intake_identity_alias_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(intake_identity_alias_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(intake_identity_alias_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME intake_identity_alias COMMAND intake_identity_alias_test)
    add_executable(intake_ledger_test tests/intake/test_ledger.c src/recomp_rt/win/intake_ledger.c)
    target_include_directories(intake_ledger_test PRIVATE src/recomp_rt/win)
    add_test(NAME intake_ledger COMMAND intake_ledger_test)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND NOT APPLE)
        add_executable(training_capacity_test tests/intake/test_training_capacity.c src/recomp_rt/win/club_teams.c)
        target_include_directories(training_capacity_test PRIVATE src/recomp_rt src/recomp_rt/win)
        target_compile_options(training_capacity_test PRIVATE -ffunction-sections -fdata-sections)
        target_link_options(training_capacity_test PRIVATE -Wl,--gc-sections)
        add_test(NAME training_capacity COMMAND training_capacity_test)
    endif()
    add_executable(historical_intake_test tests/intake/test_runtime.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(historical_intake_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(historical_intake_test PRIVATE Threads::Threads)
    add_executable(academy_lifecycle_test tests/intake/test_academy_lifecycle.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(academy_lifecycle_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME academy_career_lifecycle COMMAND academy_lifecycle_test)
    add_executable(camarda_2022_test tests/intake/test_camarda_2022.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(camarda_2022_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME camarda_2022_club_alias COMMAND camarda_2022_test)
    add_test(NAME initial_historical_priority COMMAND camarda_2022_test 1950)
    add_executable(camarda_saved_test tests/intake/test_camarda_saved.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(camarda_saved_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME camarda_saved_club_alias COMMAND camarda_saved_test)
    add_test(NAME camarda_january_new_career COMMAND camarda_saved_test new)
    add_executable(import_variants_test tests/import/test_variants.c src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c)
    add_executable(add_only_bundle_test tests/import/test_add_only_bundle.c src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c)
    target_include_directories(add_only_bundle_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME early_football_add_only COMMAND add_only_bundle_test)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_executable(injury_population_test tests/intake/test_injury_population.c)
        target_compile_options(injury_population_test PRIVATE -ffunction-sections -fdata-sections)
        target_link_options(injury_population_test PRIVATE -Wl,--gc-sections)
        add_test(NAME historical_injury_population COMMAND injury_population_test)
    endif()
    target_include_directories(import_variants_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME import_identity_variants COMMAND import_variants_test)
    add_executable(missing_player_recovery_test tests/intake/test_missing_recovery.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(missing_player_recovery_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME missing_player_recovery COMMAND missing_player_recovery_test)
    add_executable(historical_creation_test tests/intake/test_historical_creation.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(historical_creation_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME historical_creation COMMAND historical_creation_test)
    add_executable(historical_rosters_test tests/intake/test_historical_rosters.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(historical_rosters_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME historical_rosters COMMAND historical_rosters_test)
    add_executable(reported_messi_test tests/intake/test_reported_messi.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(reported_messi_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME reported_messi COMMAND reported_messi_test)
    add_executable(database_integrity_test tests/intake/test_database_integrity.c src/recomp_rt/win/database_integrity.c)
    target_include_directories(database_integrity_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME database_integrity COMMAND database_integrity_test)
    add_test(NAME new_game_player_snapshot COMMAND historical_intake_test)
    add_test(NAME new_game_player_leap_birthday COMMAND historical_intake_test --leap-birthday)
    add_test(NAME new_game_player_b_team_contract COMMAND historical_intake_test --b-team)
    add_test(NAME new_game_player_complete_attributes COMMAND historical_intake_test --complete-attributes)
    add_test(NAME new_game_player_partial_identity COMMAND historical_intake_test --partial-placement)
    add_test(NAME new_game_player_full_table COMMAND historical_intake_test --full-player-table)
    add_executable(starting_profile_merge_test tests/intake/test_starting_profile_merge.c
        src/recomp_rt/win/historical_intake.c src/recomp_rt/win/academy_state.c src/recomp_rt/win/historical_capacity.c src/recomp_rt/win/historical_attributes.c
        src/recomp_rt/win/intake_ledger.c src/recomp_rt/win/club_teams.c src/recomp_rt/win/intake_preference_sort.c)
    target_include_directories(starting_profile_merge_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME starting_profile_higher_pa COMMAND starting_profile_merge_test)
    add_test(NAME starting_profile_higher_ca COMMAND starting_profile_merge_test --better-ca)
    add_test(NAME starting_profile_alias COMMAND starting_profile_merge_test --better-ca --alias)
    add_executable(career_ends_test tests/intake/test_career_ends.c)
    target_include_directories(career_ends_test PRIVATE src/recomp_rt/win)
    add_test(NAME historical_career_ends COMMAND career_ends_test)
    add_executable(ability_pool_test tests/intake/test_ability_pool.c src/recomp_rt/win/ability_pool.c)
    target_include_directories(ability_pool_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME ability_pool_growth COMMAND ability_pool_test)
    add_executable(historical_positions_test tests/intake/test_positions.c src/recomp_rt/win/historical_attributes.c)
    target_include_directories(historical_positions_test PRIVATE src/recomp_rt/win)
    add_test(NAME historical_positions COMMAND historical_positions_test)
    add_executable(zip_picker_test tests/host/test_zip_picker.c src/recomp_rt/host/posix.c)
    add_test(NAME zip_picker COMMAND zip_picker_test)
    add_executable(identify_cache_test tests/seasons/test_identify_cache.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/win/dbfolders.c src/recomp_rt/host/posix.c)
    target_include_directories(identify_cache_test PRIVATE src/recomp_rt/win)
    add_test(NAME identify_cache COMMAND identify_cache_test)
    add_executable(player_visibility_test tests/intake/test_player_visibility.c
        src/recomp_rt/win/player_visibility.c src/recomp_rt/win/playersearch.c src/recomp_rt/win/roster_selection.c src/recomp_rt/win/club_teams.c)
    target_include_directories(player_visibility_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME player_visibility COMMAND player_visibility_test)
    add_executable(player_import_prepare_test tests/import/test_prepare_cleanup.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/win/seasons_table.c
        src/recomp_rt/win/season_dates_table.c src/recomp_rt/host/posix.c)
    target_include_directories(player_import_prepare_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME player_import_prepare COMMAND player_import_prepare_test)
    add_executable(player_import_compact_test tests/import/test_compact.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/win/seasons_table.c
        src/recomp_rt/win/season_dates_table.c src/recomp_rt/host/posix.c)
    target_include_directories(player_import_compact_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME player_import_compact COMMAND player_import_compact_test)
    add_executable(player_import_capacity_test tests/import/test_save_capacity.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/win/seasons_table.c
        src/recomp_rt/win/season_dates_table.c src/recomp_rt/host/posix.c)
    target_include_directories(player_import_capacity_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME player_import_capacity COMMAND player_import_capacity_test)
    add_test(NAME player_import_consolidated COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/import/test_consolidated.py")
    add_test(NAME player_import_native COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/import/test_import.py")
    set_tests_properties(player_import_native PROPERTIES ENVIRONMENT "CC=${CMAKE_C_COMPILER}")
    add_executable(player_import_sample_test tests/import/test_import_sample.c
        src/recomp_rt/win/player_import.c src/recomp_rt/win/seasons_zip.c
        src/recomp_rt/win/seasons_table.c src/recomp_rt/win/season_dates_table.c src/recomp_rt/host/posix.c)
    target_include_directories(player_import_sample_test PRIVATE src/recomp_rt src/recomp_rt/win)
    if(DEFINED ENV{CM0102_INTAKE_SAMPLE_ZIP})
        add_test(NAME player_import_sample COMMAND player_import_sample_test "$ENV{CM0102_INTAKE_SAMPLE_ZIP}")
    endif()
    if(NOT APPLE)
        add_executable(visible_external_save_test tests/savename/test_visible_external.c src/recomp_rt/host/posix.c)
        target_include_directories(visible_external_save_test PRIVATE src/recomp_rt src/recomp_rt/win)
        target_compile_options(visible_external_save_test PRIVATE -ffunction-sections -fdata-sections)
        target_link_options(visible_external_save_test PRIVATE "LINKER:--gc-sections" "LINKER:--wrap=host_open_folder")
        add_test(NAME visible_external_save COMMAND visible_external_save_test)
        add_executable(save_locations_test tests/savename/test_save_locations.c
            src/recomp_rt/win/files.c src/recomp_rt/host/posix.c)
        target_include_directories(save_locations_test PRIVATE src/recomp_rt src/recomp_rt/win)
        target_compile_options(save_locations_test PRIVATE -ffunction-sections -fdata-sections)
        target_link_options(save_locations_test PRIVATE "LINKER:--gc-sections" "LINKER:--wrap=host_open_folder")
        add_test(NAME save_locations COMMAND save_locations_test)
        add_test(NAME save_locations_custom COMMAND save_locations_test --custom)
    endif()
    add_executable(player_import_screen_test tests/import/test_import_screen.c src/recomp_rt/win/player_import_screen.c)
    target_include_directories(player_import_screen_test PRIVATE tests/import/fake_sdl src/recomp_rt src/recomp_rt/win)
    add_test(NAME player_import_screen COMMAND player_import_screen_test)
    add_executable(player_import_reload_test tests/intake/test_import_reload.c
        src/recomp_rt/win/season_dates.c src/recomp_rt/host/posix.c)
    target_include_directories(player_import_reload_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(player_import_reload_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(player_import_reload_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(player_import_reload_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME player_import_reload COMMAND player_import_reload_test)
    add_test(NAME player_import_reload_code_off COMMAND player_import_reload_test --season-code-off)
    add_executable(setup_preset_test tests/options/test_setup_preset.c
        src/recomp_rt/win/setup_preset.c src/recomp_rt/win/season_league_entries.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c src/recomp_rt/win/playable_divisions.c)
    target_include_directories(setup_preset_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME setup_preset COMMAND setup_preset_test)
    add_executable(historical_names_test tests/intake/test_names.c
        src/recomp_rt/win/historical_names.c src/recomp_rt/win/prepared_names.c src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c)
    target_include_directories(historical_names_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(historical_names_test PRIVATE Threads::Threads)
    add_test(NAME historical_intake_names COMMAND historical_names_test)
    # Exercise the actual file layer and load wrapper with original services
    # doubled; discard unrelated Windows imports from these focused targets.
    add_executable(historical_memory_files_test tests/intake/test_memory_files.c
        src/recomp_rt/win/files.c src/recomp_rt/win/historical_names.c src/recomp_rt/win/prepared_names.c src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c)
    target_include_directories(historical_memory_files_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(historical_memory_files_test PRIVATE Threads::Threads)
    add_executable(historical_load_order_test tests/intake/test_load_order.c
        src/recomp_rt/win/season.c src/recomp_rt/win/roster_slots.c src/recomp_rt/roster_rebuild.c
        src/recomp_rt/win/playable_divisions.c)
    target_include_directories(historical_load_order_test PRIVATE src/recomp_rt src/recomp_rt/win)
    foreach(intake_regression historical_memory_files_test historical_load_order_test)
        target_compile_options(${intake_regression} PRIVATE -ffunction-sections -fdata-sections)
        if(APPLE)
            target_link_options(${intake_regression} PRIVATE "LINKER:-dead_strip")
        else()
            target_link_options(${intake_regression} PRIVATE "LINKER:--gc-sections")
        endif()
    endforeach()
    add_executable(june_history_io_test tests/seasons/test_june_history_io.c
        src/recomp_rt/win/files.c src/recomp_rt/win/historical_names.c src/recomp_rt/win/prepared_names.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c)
    target_include_directories(june_history_io_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(june_history_io_test PRIVATE Threads::Threads)
    target_compile_options(june_history_io_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(june_history_io_test PRIVATE "LINKER:-dead_strip")
    else()
        target_link_options(june_history_io_test PRIVATE "LINKER:--gc-sections")
    endif()
    add_test(NAME june_history_io COMMAND june_history_io_test)
    add_test(NAME historical_memory_files COMMAND historical_memory_files_test)
    add_test(NAME historical_load_order COMMAND historical_load_order_test)
    add_test(NAME historical_load_order_code_off COMMAND historical_load_order_test --season-code-off)
    # The key competition check of a load (0.6.1 item 10): the names of the player's cm0102.exe and its Data.
    add_executable(season_load_check_test tests/seasons/test_season_load_check.c
        src/recomp_rt/win/season_load_check.c src/cm3/key_comp_names.c src/cm3/key_ids_table.c)
    target_include_directories(season_load_check_test PRIVATE src/recomp_rt/win include)
    target_link_libraries(season_load_check_test PRIVATE Threads::Threads)
    get_filename_component(CM0102_GAME_DIR "${CM0102_EXE}" DIRECTORY)
    add_test(NAME season_load_check COMMAND season_load_check_test "${CM0102_EXE}" "${CM0102_GAME_DIR}/Data")
    # The nation rules (0.6.0 slice 17): windows, foreign player limits and the work permit rule. The encoder reads
    # the research parts; its outputs are committed and checked here; the lookup runs on the C table.
    add_executable(season_nation_test tests/seasons/test_season_nation.c src/recomp_rt/win/season_nation.c
        src/recomp_rt/win/season_nation_table.c)
    target_include_directories(season_nation_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_nation COMMAND season_nation_test)
    # The row A18 list of the season part (0.6.1 item 4): its write keeps inside its size.
    add_executable(season_friendly_part_test tests/seasons/test_season_friendly_part.c
        src/recomp_rt/win/season_friendly_dates.c)
    target_include_directories(season_friendly_part_test PRIVATE src/recomp_rt/win src/recomp_rt)
    add_test(NAME season_friendly_part COMMAND season_friendly_part_test)
    add_test(NAME season_encode_rules COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/test_encode_rules.py")
    # The league rules (0.6.0 slice 19): play-off places, splits and calendars. The outputs are committed.
    add_test(NAME season_encode_leagues COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/test_encode_leagues.py")
    # Games to 2300 (future testing, step 1): every season function that reads no game memory, from 2001 to 2300, with
    # the days round 28 February 2100, 2200 and 2300. Known faults: tests/seasons/future/known_faults.tsv.
    add_executable(future_2300_test tests/seasons/future/test_future_2300.c
        src/recomp_rt/win/season_intl_rules.c src/recomp_rt/win/season_intl_table.c
        src/recomp_rt/win/season_nl_rules.c src/recomp_rt/win/season_nl_table.c
        src/recomp_rt/win/season_uefa_table.c src/recomp_rt/win/season_uefa_lookup.c
        src/recomp_rt/win/season_uefa_ko_lookup.c src/recomp_rt/win/season_uefa_dates_table.c
        src/recomp_rt/win/season_uefa_days.c src/recomp_rt/win/season_fifa_days_table.c
        src/recomp_rt/win/season_cups.c src/recomp_rt/win/season_cups_table.c src/si/date.c
        src/recomp_rt/win/season_years.c)
    target_include_directories(future_2300_test PRIVATE src/recomp_rt/win include)
    target_compile_options(future_2300_test PRIVATE -O2)    # 300 years of days: seconds, not half a minute
    add_test(NAME future_2300 COMMAND future_2300_test "${CMAKE_SOURCE_DIR}/tests/seasons/future/known_faults.tsv")
    # The expected rule of every competition (the input of the history checker): its columns and values.
    add_test(NAME future_competitions COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/future/competitions_check.py")
    # The run set and its release check (0.6.2 slice 15), without a game: tests/seasons/future/run_set_test.py.
    add_test(NAME future_run_set COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/future/run_set_test.py")
    add_executable(winfit_test tests/winfit/test_winfit.c)
    target_include_directories(winfit_test PRIVATE src/recomp_rt/win)
    add_test(NAME winfit COMMAND winfit_test)
    add_executable(winpresent_test tests/winscale/test_winpresent.c src/recomp_rt/win/winpresent.c)
    target_include_directories(winpresent_test PRIVATE src/recomp_rt/win ${SDL2_INCLUDE_DIRS})
    target_link_libraries(winpresent_test PRIVATE ${SDL2_LIBRARIES})
    add_test(NAME winpresent COMMAND winpresent_test)
    add_executable(winscale_test tests/winscale/test_winscale.c)
    target_include_directories(winscale_test PRIVATE src/recomp_rt/win)
    add_test(NAME winscale COMMAND winscale_test)
    add_executable(savename_test tests/savename/test_cp1252.c)
    target_include_directories(savename_test PRIVATE src/recomp_rt/win)
    add_test(NAME savename COMMAND savename_test)
    # File name parts that are not UTF-8 (0.6.0 slice 15): win_host_path turns them into UTF-8.
    add_executable(path_utf8_test tests/pathutf8/test_path_utf8.c)
    target_include_directories(path_utf8_test PRIVATE src/recomp_rt/win)
    add_test(NAME path_utf8 COMMAND path_utf8_test)
    add_executable(draw_test tests/draw/test_draw.c src/recomp_rt/win/draw.c)
    target_include_directories(draw_test PRIVATE src/recomp_rt/win)
    add_test(NAME draw COMMAND draw_test)
    add_executable(pickscore_test tests/picker/test_pick_score.c)
    target_include_directories(pickscore_test PRIVATE src/recomp_rt/win)
    add_test(NAME pickscore COMMAND pickscore_test)
    add_executable(pdf_test tests/pdfprint/test_pdf.c src/recomp_rt/win/pdf.c)
    target_include_directories(pdf_test PRIVATE src/recomp_rt/win)
    add_test(NAME pdf COMMAND pdf_test)
    add_executable(attribute_trends_test tests/groups/test_attribute_trends.c
        src/recomp_rt/win/attribute_trends.c src/recomp_rt/win/draw.c)
    target_include_directories(attribute_trends_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(attribute_trends_test PRIVATE m)
    add_test(NAME attribute_trends COMMAND attribute_trends_test)
    add_executable(intake_news_test tests/intake/test_news_visibility.c src/recomp_rt/win/intake_news.c src/recomp_rt/win/club_teams.c)
    target_include_directories(intake_news_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME intake_news COMMAND intake_news_test)
    add_executable(intake_arrival_news_test tests/intake/test_arrival_news.c src/recomp_rt/win/intake_arrival_news.c)
    target_include_directories(intake_arrival_news_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME intake_arrival_news COMMAND intake_arrival_news_test)
    add_executable(hidden_search_test tests/options/test_hidden_search.c src/recomp_rt/win/hidden_search.c src/recomp_rt/win/hidden_search_ui.c)
    target_include_directories(hidden_search_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME hidden_search COMMAND hidden_search_test)
    add_executable(profile_extras_test tests/groups/test_profile_extras.c
        src/recomp_rt/win/groups.c src/recomp_rt/win/groups_layout.c src/recomp_rt/win/regen_origin.c src/recomp_rt/win/regen_origin_ui.c)
    target_include_directories(profile_extras_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(profile_extras_test PRIVATE -ffunction-sections -fdata-sections)
    add_executable(updates_screen_test tests/options/test_updates_screen.c)
    target_include_directories(updates_screen_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_compile_options(updates_screen_test PRIVATE -ffunction-sections -fdata-sections)
    if(APPLE)
        target_link_options(profile_extras_test PRIVATE -Wl,-dead_strip)
        target_link_options(updates_screen_test PRIVATE -Wl,-dead_strip)
    else()
        target_link_options(profile_extras_test PRIVATE -Wl,--gc-sections)
        target_link_options(updates_screen_test PRIVATE -Wl,--gc-sections)
    endif()
    add_test(NAME updates_screen COMMAND updates_screen_test)
    add_test(NAME profile_extras COMMAND profile_extras_test)
    add_executable(groups_test tests/groups/test_groups.c src/recomp_rt/win/groups_layout.c)
    target_include_directories(groups_test PRIVATE src/recomp_rt/win)
    add_test(NAME groups COMMAND groups_test)
    add_executable(compare_test tests/compare/test_compare.c src/recomp_rt/win/compare_layout.c
        src/recomp_rt/win/groups_layout.c)
    target_include_directories(compare_test PRIVATE src/recomp_rt/win)
    target_link_libraries(compare_test PRIVATE m)
    add_test(NAME compare COMMAND compare_test)
endif()


# The recompiled original (docs/specs/2026-10-14-recompile-spec.md). tools/recomp translates the
# player's own cm0102.exe into C in the build folder; that C is a build product and stays out of git.
# By default the first cm0102.exe in a folder above the repo (a git worktree sits deeper).
set(CM0102_EXE_DEFAULT "${CMAKE_SOURCE_DIR}/../cm0102.exe")
set(dir "${CMAKE_SOURCE_DIR}")
foreach(level RANGE 6)
    get_filename_component(dir "${dir}" DIRECTORY)
    if(EXISTS "${dir}/cm0102.exe")
        set(CM0102_EXE_DEFAULT "${dir}/cm0102.exe")
        break()
    endif()
endforeach()
set(CM0102_EXE "${CM0102_EXE_DEFAULT}" CACHE FILEPATH "The player's cm0102.exe")
if(EXISTS "$ENV{HOME}/.venvs/cm0102/bin/python")
    set(RECOMP_PYTHON_DEFAULT "$ENV{HOME}/.venvs/cm0102/bin/python")
else()
    set(RECOMP_PYTHON_DEFAULT "python3")
endif()
set(RECOMP_PYTHON "${RECOMP_PYTHON_DEFAULT}" CACHE FILEPATH "A Python with capstone, for tools/recomp")
if(NOT WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/original/cm0102.exe")
    add_test(NAME commentary_hooks COMMAND "${RECOMP_PYTHON}" "${CMAKE_SOURCE_DIR}/tests/match/test_commentary_hooks.py")
    add_test(NAME june_sort_differential COMMAND "${RECOMP_PYTHON}" "${CMAKE_SOURCE_DIR}/tests/seasons/test_june_sort.py")
endif()
# Archive import is an explicit action in the start screen. This optional
# developer target remains available, but is never a build/install dependency.
set(HISTORICAL_SEASONS_DIR "" CACHE PATH "Optional ZIP input for the explicit historical_intake_pack developer target")
set(HISTORICAL_INTAKE_PACK "${CMAKE_BINARY_DIR}/Seasons/historical-intake.bin")
if(HISTORICAL_SEASONS_DIR)
    add_custom_target(historical_intake_pack
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/intake/catalog.py" prepare
            --seasons "${HISTORICAL_SEASONS_DIR}" --output "${HISTORICAL_INTAKE_PACK}"
        COMMENT "Preparing the optional offline developer catalogue" VERBATIM)
endif()
# Competition history between 2001 and the start season (0.6.0 slice 11c): the C table matches plan.tsv and
# every row is valid. A Python test, so it runs on every platform.
enable_testing()
add_test(NAME season_history_table COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_table.py" --check)
add_test(NAME historical_player_intake COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/intake/test_catalog.py")
add_test(NAME prepared_player_package COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/import/test_ready_package.py")
add_test(NAME runtime_symbols COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/recomp/test_runtime_symbols.py")
# The .dmg window background shows the logo art alone, with no drawn GOLD EDITION line under it (0.6.1
# item 1). Needs Pillow, so a skip (77) without it.
add_test(NAME dmg_background COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/mac/dmg_background_check.py")
set_tests_properties(dmg_background PROPERTIES SKIP_RETURN_CODE 77)

if(EXISTS "${CM0102_EXE}")
    set(RECOMP_SHARDS 128)
    set(RECOMP_OUT "${CMAKE_BINARY_DIR}/recomp")
    set(RECOMP_GEN "${RECOMP_OUT}/gen/table.c" "${RECOMP_OUT}/gen/functions.h")
    math(EXPR RECOMP_LAST "${RECOMP_SHARDS} - 1")
    foreach(i RANGE ${RECOMP_LAST})
        string(LENGTH "${i}" n)
        if(n EQUAL 1)
            set(i "00${i}")
        elseif(n EQUAL 2)
            set(i "0${i}")
        endif()
        list(APPEND RECOMP_GEN "${RECOMP_OUT}/gen/fn_${i}.c")
    endforeach()
    file(GLOB RECOMP_WIN CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/*.c")
    file(GLOB RECOMP_TOOL CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tools/recomp/*.py")
    set(RECOMP_RUNTIME_ARGS "")
    foreach(f ${RECOMP_WIN})
        list(APPEND RECOMP_RUNTIME_ARGS --runtime "${f}")
    endforeach()
    add_custom_command(
        OUTPUT "${RECOMP_OUT}/recomp.stamp"
        BYPRODUCTS ${RECOMP_GEN}
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/recomp/recomp.py"
            --exe "${CM0102_EXE}" --out "${RECOMP_OUT}"
            --functions "${CMAKE_SOURCE_DIR}/tools/recomp/functions.txt" --all --entries 0x947a13
            --shards ${RECOMP_SHARDS} ${RECOMP_RUNTIME_ARGS} --stamp "${RECOMP_OUT}/recomp.stamp"
        DEPENDS ${RECOMP_TOOL} "${CMAKE_SOURCE_DIR}/tools/recomp/nicks_sites.json" "${CMAKE_SOURCE_DIR}/tools/recomp/functions.txt" ${RECOMP_WIN}
            "${CMAKE_SOURCE_DIR}/src/recomp_rt/rt.c" "${CMAKE_SOURCE_DIR}/src/recomp_rt/heap.c"
        COMMENT "Recompiling cm0102.exe to C"
        VERBATIM)
    add_custom_target(recomp_gen DEPENDS "${RECOMP_OUT}/recomp.stamp")

    # The host functions (src/recomp_rt/host.h): Windows when cross-compiled with mingw-w64, else POSIX.
    if(WIN32)
        set(RECOMP_HOST src/recomp_rt/host/win32.c)
    else()
        set(RECOMP_HOST src/recomp_rt/host/posix.c)
    endif()
    add_executable(cm0102_recomp ${RECOMP_GEN}
        src/recomp_rt/rt.c
        src/recomp_rt/heap.c
        src/recomp_rt/roster.c
        src/recomp_rt/roster_game.c
        src/recomp_rt/roster_rebuild.c
        ${RECOMP_HOST}
        ${RECOMP_WIN}
        src/cm3/key_comp_names.c
        src/cm3/key_ids_table.c
    )
    # The key table of set_key_ids for the load check (season_load_check.c): the port's headers for these two only.
    set_source_files_properties(src/cm3/key_comp_names.c src/cm3/key_ids_table.c TARGET_DIRECTORY cm0102_recomp
        PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/include")
    add_dependencies(cm0102_recomp recomp_gen)
    # The host qsort of the player history lists (qsort6.c) sorts as the recompiled qsort 0x945333 does,
    # rows and eax, so "Player histories" is faster and the game stays the same (rule Q152).
    get_filename_component(CM0102_EXE_DIR "${CM0102_EXE}" DIRECTORY)
    add_test(NAME qsort6 COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(qsort6 PROPERTIES ENVIRONMENT
        "RECOMP_QSORT_TEST=1;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/qsort6-user")
    # 0.6.0 slice 11c: the build stops when the history table is not the one plan.tsv gives, or a row is not valid.
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/history.ok"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_table.py" --check
            --stamp "${CMAKE_BINARY_DIR}/seasons/history.ok"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_table.py"
            "${CMAKE_SOURCE_DIR}/docs/research/history-0.6.0/plan.tsv"
            "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/season_history_table.c"
        COMMENT "Checking the competition history table"
        VERBATIM)
    add_custom_target(season_history_check DEPENDS "${CMAKE_BINARY_DIR}/seasons/history.ok")
    add_dependencies(cm0102_recomp season_history_check)
    # 0.6.0 slice 12: the competition classes of the rules report (from the exe, not committed) and the
    # rules table of the game (Seasons/rules.tsv of the download; tests read it with RECOMP_RULES_TABLE).
    file(GLOB RULES_PARTS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/*.tsv")
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/comp_classes.c"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_comp_classes.py"
            --exe "${CM0102_EXE}" --out "${CMAKE_BINARY_DIR}/seasons/comp_classes.c"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_comp_classes.py" "${CMAKE_SOURCE_DIR}/tools/recomp/pe.py"
            "${CMAKE_SOURCE_DIR}/docs/research/function-map/names.tsv"
        COMMENT "Finding the competition classes of cm0102.exe"
        VERBATIM)
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/rules.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
            --out "${CMAKE_BINARY_DIR}/seasons/rules.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py" ${RULES_PARTS}
        COMMENT "Making the rules table"
        VERBATIM)
    # 0.6.0 slice 15: the names table (Seasons/names.tsv) and the club moves table (Seasons/clubs.tsv).
    file(GLOB CLUBS_PARTS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/*-clubs.tsv")
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/names.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_names.py"
            --out "${CMAKE_BINARY_DIR}/seasons/names.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_names.py" "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
            "${CMAKE_SOURCE_DIR}/docs/research/historical-competition-names.tsv"
            ${RULES_PARTS}
        COMMENT "Making the names table"
        VERBATIM)
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/clubs.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py"
            --out "${CMAKE_BINARY_DIR}/seasons/clubs.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py" "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
            ${RULES_PARTS} ${CLUBS_PARTS}
        COMMENT "Making the club moves table"
        VERBATIM)
    # 0.6.0 slice 15b: the club records table (Seasons/club_records.tsv).
    file(GLOB CLUB_RECORDS_PARTS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/club-records-0.6.0/*.tsv")
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/club_records.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_club_records.py"
            --out "${CMAKE_BINARY_DIR}/seasons/club_records.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_club_records.py" "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py"
            ${RULES_PARTS} ${CLUBS_PARTS} ${CLUB_RECORDS_PARTS}
        COMMENT "Making the club records table"
        VERBATIM)
    add_custom_target(seasons_rules ALL DEPENDS "${CMAKE_BINARY_DIR}/seasons/rules.tsv"
        "${CMAKE_BINARY_DIR}/seasons/names.tsv" "${CMAKE_BINARY_DIR}/seasons/clubs.tsv"
        "${CMAKE_BINARY_DIR}/seasons/club_records.tsv")
    set(ITALY_CATALOGUES "${CMAKE_SOURCE_DIR}/packaging/lower-leagues/italy")
    set(ITALY_PYRAMID_PROFILE "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/season_pyramid_italy.inc")
    file(GLOB ITALY_CATALOG_FILES CONFIGURE_DEPENDS "${ITALY_CATALOGUES}/*.json")
    add_custom_command(
        OUTPUT "${RECOMP_OUT}/gen/italian_pyramid_roster.inc"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_pyramid_roster.py"
            --catalogues "${ITALY_CATALOGUES}" --profile "${ITALY_PYRAMID_PROFILE}"
            --out "${RECOMP_OUT}/gen/italian_pyramid_roster.inc"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_pyramid_roster.py"
            "${ITALY_PYRAMID_PROFILE}" ${ITALY_CATALOG_FILES}
        COMMENT "Building the Italian pyramid roster"
        VERBATIM)
    target_sources(cm0102_recomp PRIVATE "${CMAKE_BINARY_DIR}/seasons/comp_classes.c"
        "${RECOMP_OUT}/gen/italian_pyramid_roster.inc")
    if(TARGET subteam_preparation_test)
        target_sources(subteam_preparation_test PRIVATE "${RECOMP_OUT}/gen/italian_pyramid_roster.inc")
        target_include_directories(subteam_preparation_test PRIVATE "${RECOMP_OUT}/gen")
    endif()
    add_dependencies(cm0102_recomp seasons_rules)
    # The season change (0.6.0 slice 16): the committed wraps of start_new_season match the class table.
    add_test(NAME season_starts COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_start_wraps.py"
        --exe "${CM0102_EXE}" --classes "${CMAKE_BINARY_DIR}/seasons/comp_classes.c" --check)
    # League sizes (0.6.0 slice 18): the committed wraps of set_up_rules match tools/recomp/league_sizes.py.
    add_test(NAME season_size_wraps COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_size_wraps.py" --check)
    # Cup lists (0.6.2 item 64): every cup list of the original starts cleared in a season game.
    add_test(NAME cup_list_clear COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_list_clear_check.py"
        --exe "${CM0102_EXE}")
    target_include_directories(cm0102_recomp PRIVATE src/recomp_rt src/recomp_rt/win "${RECOMP_OUT}/gen"
        ${SDL2_INCLUDE_DIRS})
    if(NOT WIN32)
        target_link_libraries(cm0102_recomp PRIVATE Threads::Threads)
    endif()
    target_compile_definitions(cm0102_recomp PRIVATE GOLD_DIAGNOSTIC_LOG=1 CM0102_DEFAULT_EXE="${CM0102_EXE}"
        CM0102_VERSION="${CM0102_DISPLAY_VERSION}")
    if(PROJECT_VERSION_MAJOR GREATER_EQUAL 3)
        set_property(SOURCE src/recomp_rt/win/season_asia.c APPEND
            PROPERTY COMPILE_DEFINITIONS GOLD_BUNDLED_COMPETITIONS=1)
    endif()
    # The generated C: exact integer wrap, no strict aliasing, no warnings (it is not read by people).
    set_source_files_properties(${RECOMP_GEN} PROPERTIES GENERATED TRUE COMPILE_OPTIONS "-O1;-w")
    target_compile_options(cm0102_recomp PRIVATE -fno-strict-aliasing -fwrapv -O1)
    # Every call of the original is a host call: give the main thread a deep stack.
    if(WIN32)
        include(packaging/windows/windows.cmake)
        add_executable(gold_prepare_players tools/players/prepare_players.c tools/players/clean_zips.c tools/players/prepare_database.c
            src/recomp_rt/win/player_import.c src/recomp_rt/win/seasons_zip.c
            src/recomp_rt/win/seasons_table.c src/recomp_rt/win/season_dates_table.c
            src/recomp_rt/win/historical_names.c src/recomp_rt/win/prepared_names.c
            src/recomp_rt/host/win32.c)
        target_include_directories(gold_prepare_players PRIVATE src/recomp_rt src/recomp_rt/win)
        # The offline importer scans and verifies multi-GB source histories.
        # Keep it optimized even in single-config builds without BUILD_TYPE.
        target_compile_options(gold_prepare_players PRIVATE -O2 -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections)
        target_link_options(gold_prepare_players PRIVATE -static -s "LINKER:--gc-sections")
        target_link_libraries(gold_prepare_players PRIVATE comdlg32 shell32 ole32 uuid)
        set_target_properties(gold_prepare_players PROPERTIES OUTPUT_NAME "add from downloaded database")
        configure_file(packaging/windows/preparer.rc.in "${CMAKE_BINARY_DIR}/preparer.rc" @ONLY)
        set_source_files_properties("${CMAKE_BINARY_DIR}/preparer.rc" PROPERTIES OBJECT_DEPENDS "${CM0102_ICO}")
        target_sources(gold_prepare_players PRIVATE "${CMAKE_BINARY_DIR}/preparer.rc")


    else()
        if(APPLE)
            target_link_options(cm0102_recomp PRIVATE "LINKER:-stack_size,0x10000000")
        endif()
        target_link_libraries(cm0102_recomp PRIVATE ${SDL2_LIBRARIES} m)
    endif()
else()
    message(STATUS "cm0102_recomp: ${CM0102_EXE} not found, so the recompiled game is not built")
endif()

# The Mac download (docs/specs/2026-10-14-re-signed-edition-release-spec.md, slice 5).
#   cmake -B build -DCM0102_GAME_DIR=<clean files folder> [-DCM0102_ICNS=<icon.icns>] ...
#   cmake --build build --target mac_dmg
# tools/mac/make_app.sh builds the app for arm64 and x86_64, joins them with lipo, bundles SDL2, signs ad
# hoc and writes the .dmg. tools/mac/check_package.py checks the result (target mac_check).
if(APPLE AND TARGET cm0102_recomp)
    set(CM0102_GAME_DIR "" CACHE PATH "Folder with the clean files (cm0102.exe, Data, Pictures) for the Mac app")
    set(CM0102_ICNS "" CACHE FILEPATH "Optional .icns file for the app icon. No icon is committed.")
    set(CM0102_SDL2_PREFIX_ARM64 "/opt/homebrew" CACHE PATH "SDL2 prefix (lib and include) built for arm64")
    set(CM0102_SDL2_PREFIX_X86_64 "" CACHE PATH "SDL2 prefix built for x86_64. Empty: the app is arm64 only")
    set(CM0102_APP_OUT "${CMAKE_BINARY_DIR}/mac" CACHE PATH "Output folder of the .app and .dmg")
    add_custom_target(mac_dmg
        COMMAND "${CMAKE_SOURCE_DIR}/tools/mac/make_app.sh"
            --game "${CM0102_GAME_DIR}" --exe "${CM0102_EXE}" --icns "${CM0102_ICNS}"
            --sdl2-arm64 "${CM0102_SDL2_PREFIX_ARM64}" --sdl2-x86_64 "${CM0102_SDL2_PREFIX_X86_64}"
            --out "${CM0102_APP_OUT}" --version "${PROJECT_VERSION}"
        COMMENT "Making the Mac app and .dmg"
        VERBATIM USES_TERMINAL)
    set(CM0102_CHECK_ARCHS "")
    if(NOT CM0102_SDL2_PREFIX_X86_64)
        set(CM0102_CHECK_ARCHS --archs arm64)
    endif()
    add_custom_target(mac_check
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/mac/check_package.py"
            "${CM0102_APP_OUT}/CM-01-02-Gold-Edition-${PROJECT_VERSION}-mac.dmg"
            --version "${PROJECT_VERSION}" ${CM0102_CHECK_ARCHS}
        COMMENT "Checking the Mac download"
        VERBATIM USES_TERMINAL)
endif()
