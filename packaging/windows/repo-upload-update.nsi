; Update 07: preparer, safe CSV reimport and repository upload scripts.
; The installed PR54 game executable and its intake optimization are preserved.
!ifndef PREPARER
 !error "Give PREPARER"
!endif
!ifndef OUT_FILE
 !error "Give OUT_FILE"
!endif
Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "${__FILEDIR__}/player-tools.nsh"
Name "Gold Edition - Aggiornamento 07 - Invio repo e CSV"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "Italian"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_OK|MB_ICONSTOP "Richiede Windows x64."
  Abort
 ${EndIf}
 SetRegView 64
 ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "InstallLocation"
 ${If} $0 != ""
  StrCpy $INSTDIR $0
 ${EndIf}
FunctionEnd
Section "Preparatore 07, invio repo e CSV"
 ${IfNot} ${FileExists} "$INSTDIR\CM 01-02 Gold Edition.exe"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona l'installazione Gold Edition esistente."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\game\Data\club.dat"
  MessageBox MB_OK|MB_ICONSTOP "Database base mancante: seleziona la cartella Gold Edition completa."
  Abort
 ${EndIf}
 SetOutPath "$INSTDIR\game"
 ${If} ${FileExists} "$INSTDIR\game\add from downloaded database.exe"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\game\add from downloaded database.exe" "$INSTDIR\game\add from downloaded database.exe.before-update-07"
  ${If} ${Errors}
   MessageBox MB_OK|MB_ICONSTOP "Chiudi il preparatore prima di aggiornare. Backup non riuscito."
   Abort
  ${EndIf}
 ${EndIf}
 File "/oname=add from downloaded database.exe" "${PREPARER}"
 !insertmacro InstallPlayerTools
 CreateShortCut "$INSTDIR\game\add from downloaded database.lnk" "$INSTDIR\game\add from downloaded database.exe"
 CreateShortCut "$INSTDIR\game\Compatta pacchetto giocatori.lnk" "$INSTDIR\game\add from downloaded database.exe" "--compact"
 CreateShortCut "$INSTDIR\game\Pulisci file elaborati.lnk" "$INSTDIR\game\add from downloaded database.exe" "--prune"
!ifdef PLAYER_DATA
 SetOutPath "$INSTDIR\game\PlayerData"
 File /r "${PLAYER_DATA}/*"
!endif
SectionEnd
