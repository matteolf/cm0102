; A complete staged GAME_DIR can already contain the current prepared payload.
!ifndef PLAYER_DATA_IN_GAME_DIR
; Include processed player files in both the full installer and current updater.
; Uploaded 20-MiB parts are assembled and SHA-256 checked before packaging.
!if /FileExists "${__FILEDIR__}/../player-data-upload/manifest.json"
 !ifndef PLAYER_DATA_PYTHON
  !define PLAYER_DATA_PYTHON "python"
 !endif
 !system '"${PLAYER_DATA_PYTHON}" "${__FILEDIR__}/../../tools/players/assemble_ready.py" --source "${__FILEDIR__}/../player-data-upload" --destination "${__FILEDIR__}/../player-data"' = 0
!endif
!ifndef PLAYER_DATA
 !if /FileExists "${__FILEDIR__}/../player-data/PlayerImports/current"
  !define PLAYER_DATA "${__FILEDIR__}/../player-data"
 !endif
!endif
!endif
!macro InstallPreparedPlayerData
 !ifndef PLAYER_DATA_IN_GAME_DIR
 !ifdef PLAYER_DATA
  SetOutPath "$INSTDIR\game\PlayerData\PlayerImports"
  File "${PLAYER_DATA}/PlayerImports/catalog-*.dat"
  File "${PLAYER_DATA}/PlayerImports/players-*.bin"
  File "${PLAYER_DATA}/PlayerImports/new-players.bin"
  File "${PLAYER_DATA}/PlayerImports/base-updates.bin"
  File "${PLAYER_DATA}/PlayerImports/current"
  SetOutPath "$INSTDIR\game\PlayerData\PreparedDatabases"
  File /nonfatal "${PLAYER_DATA}/PreparedDatabases/names-v1-*.bin"
 !endif
 !endif
!macroend
