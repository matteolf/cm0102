!macro InstallGoldClubCatalog
 File "/oname=catalog-club-aliases.tsv" "../catalog-club-aliases.tsv"
 SetOutPath "$INSTDIR\game\ClubOrganizations"
 File "../club-organizations/figc-2026-27.json"
 File "../club-organizations/verified-clubs.json"
 File "../club-organizations/extra-clubs.tsv"
 File "../club-organizations/researched-clubs.tsv"
 CreateDirectory "$INSTDIR\game\HistoricalClubs"
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --merge-historical-clubs "$INSTDIR\game\ClubOrganizations\extra-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  SetErrorLevel 9
  MessageBox MB_OK|MB_ICONSTOP "Could not register youth clubs."
  Quit
 ${EndIf}
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --merge-historical-clubs "$INSTDIR\game\ClubOrganizations\researched-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  SetErrorLevel 9
  MessageBox MB_OK|MB_ICONSTOP "Could not update historical clubs."
  Quit
 ${EndIf}
 SetOutPath "$INSTDIR\game\ClubOrganizations"
 File "../scouting/world-cup-2026.json"
 File "/oname=pistoia-catalog.json" "../pistoia/catalog.json"
 File "/oname=toscana-catalog.json" "../toscana/catalog.json"
 File "/oname=toscana-academies.json" "../toscana/academies.json"
 File "/oname=pistoia-clubs.tsv" "../pistoia/clubs.tsv"
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --merge-historical-clubs "$INSTDIR\game\ClubOrganizations\pistoia-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  SetErrorLevel 9
  MessageBox MB_OK|MB_ICONSTOP "Could not update the Pistoia clubs."
  Quit
 ${EndIf}
 SetOutPath "$INSTDIR\game\HistoricalCareers"
 File "../scouting/chiesina-careers.tsv"
 File "../scouting/world-cup-2026-careers.tsv"
 File "../pistoia/pistoia-careers.tsv"
 File "/oname=toscana-verified-careers.tsv" "../toscana/verified-careers.tsv"
 File "/oname=toscana-academy-careers.tsv" "../toscana/academy-careers.tsv"
 SetOutPath "$INSTDIR\game\ScoutingImports"
 File "../scouting/ScoutingImports/*"
 SetOutPath "$INSTDIR\game"
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-independent-historical "$INSTDIR\game\ScoutingImports" "$INSTDIR\game\Data"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  SetErrorLevel 8
  MessageBox MB_OK|MB_ICONSTOP "Could not import the scouting squads."
  Quit
 ${EndIf}
 DetailPrint "Updating career histories, the club catalogue and databases…"
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --repair-clubs' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  MessageBox MB_OK|MB_ICONEXCLAMATION "Club catalogue repair could not finish. Close the game and run Repair catalogue clubs from the game folder."
  SetErrorLevel 7
 ${EndIf}
!macroend
