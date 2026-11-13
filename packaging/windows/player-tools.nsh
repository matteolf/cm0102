!ifndef GOLD_PLAYER_TOOLS
!define GOLD_PLAYER_TOOLS
!macro InstallPlayerTools
  SetOutPath "$INSTDIR\game\PlayerTools"
  File "${__FILEDIR__}/../../tools/players/export_ready.ps1"
  File "${__FILEDIR__}/../../tools/players/upload_ready.ps1"
  File "${__FILEDIR__}/../../tools/players/Esporta-dati-per-GitHub.cmd"
  SetOutPath "$INSTDIR\game"
  CreateShortCut "$INSTDIR\game\Invia alla repo.lnk" "$INSTDIR\game\add from downloaded database.exe" "--send-repo"
!macroend
!endif
