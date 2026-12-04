Target amd64-unicode
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define PROGRAM "CM 01-02 Gold Edition.exe"
Name "CM 01/02 Gold Edition 3.0 - Database storico"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "3.0.0.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Database storico e catalogo regionale della Toscana"
VIAddVersionKey "FileVersion" "3.0.0"
VIAddVersionKey "LegalCopyright" "CM0102 Gold Edition"
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckInstallation
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "Italian"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_OK|MB_ICONSTOP "Questo aggiornamento richiede Windows a 64 bit."
  Abort
 ${EndIf}
 SetRegView 64
 ${If} $INSTDIR == "$PROGRAMFILES64\CM 01-02 Gold Edition"
 ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "InstallLocation"
 ${If} $0 != ""
  StrCpy $INSTDIR $0
 ${EndIf}
 ${EndIf}
FunctionEnd
Function CheckInstallation
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\cm0102.exe"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella della Gold Edition completa e chiudi il gioco prima di aggiornare."
  Abort
 ${EndIf}
FunctionEnd
Section "Programma e correzione permanente del catalogo"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-squad-catalog"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Impossibile salvare il programma precedente. Chiudi il gioco e riprova."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 SetOutPath "$INSTDIR\game"
 File "/oname=add from downloaded database.exe" "${PREPARER}"
 CreateShortCut "$INSTDIR\game\Correggi club del catalogo.lnk" "$INSTDIR\game\add from downloaded database.exe" "--repair-clubs"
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
  MessageBox MB_OK|MB_ICONSTOP "Registrazione societa giovanili non completata."
  Quit
 ${EndIf}
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --merge-historical-clubs "$INSTDIR\game\ClubOrganizations\researched-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  SetErrorLevel 9
  MessageBox MB_OK|MB_ICONSTOP "Aggiornamento delle societa storiche non completato."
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
  MessageBox MB_OK|MB_ICONSTOP "Aggiornamento delle societa di Pistoia non completato."
  Quit
 ${EndIf}
 SetOutPath "$INSTDIR\game\HistoricalCareers"
 File "../scouting/chiesina-careers.tsv"
 File "../scouting/world-cup-2026-careers.tsv"
 File "../pistoia/pistoia-careers.tsv"
 File "/oname=toscana-verified-careers.tsv" "../toscana/verified-careers.tsv"
 File "/oname=toscana-academy-careers.tsv" "../toscana/academy-careers.tsv"
 SetOutPath "$INSTDIR\game\ScoutingImports"
 File "../../packaging/scouting/ScoutingImports/*"
 SetOutPath "$INSTDIR\game"
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-independent-historical "$INSTDIR\game\ScoutingImports" "$INSTDIR\game\Data"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  SetErrorLevel 8
  MessageBox MB_OK|MB_ICONSTOP "Importazione delle rose non completata."
  Quit
 ${EndIf}
 DetailPrint "Aggiornamento delle cronologie, del catalogo e dei database..."
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --repair-clubs' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  MessageBox MB_OK|MB_ICONEXCLAMATION "Programma aggiornato, ma la correzione del catalogo non e riuscita. Il catalogo precedente e conservato. Chiudi il gioco e usa Correggi club del catalogo nella cartella game."
  SetErrorLevel 7
 ${EndIf}
SectionEnd
