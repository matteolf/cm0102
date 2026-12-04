; Update 08 preserves the installed player package.
!include "player-tools.nsh"
; Update-only installer: requires a complete existing Gold Edition installation.
!ifndef EXE
  !error "Give EXE"
!endif
!ifndef OUT_FILE
  !error "Give OUT_FILE"
!endif
; ZIPs are processed only by the separate offline preparer.
Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define PROGRAM "CM 01-02 Gold Edition.exe"
!define LEGACY_PROGRAM "CM 01-02 Bosman Edition.exe"
!ifndef UPDATE_TITLE
  !define UPDATE_TITLE "Aggiornamento 08 - Correzione categorie intake"
!endif
Name "Gold Edition - ${UPDATE_TITLE}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckInstallation
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "Italian"
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "This update requires 64-bit Windows."
    Abort
  ${EndIf}
  SetRegView 64
  ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "InstallLocation"
  ${If} $0 == ""
    ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102BosmanEdition" "InstallLocation"
  ${EndIf}
  ${If} $0 != ""
    StrCpy $INSTDIR $0
  ${EndIf}
FunctionEnd
Function CheckInstallation
  ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
  ${AndIfNot} ${FileExists} "$INSTDIR\${LEGACY_PROGRAM}"
    MessageBox MB_OK|MB_ICONSTOP "Select the folder of your existing Gold Edition installation."
    Abort
  ${EndIf}
  ${IfNot} ${FileExists} "$INSTDIR\game\cm0102.exe"
    MessageBox MB_OK|MB_ICONSTOP "The existing installation is missing game\cm0102.exe."
    Abort
  ${EndIf}
  ${IfNot} ${FileExists} "$INSTDIR\game\Data\club.dat"
    MessageBox MB_OK|MB_ICONSTOP "The existing installation is missing its game data. Install the complete Gold Edition first."
    Abort
  ${EndIf}
FunctionEnd
Section "Aggiornamento Gold Edition (Windows x64)"
  Call CheckInstallation
  SetOutPath "$INSTDIR"
  ${If} ${FileExists} "$INSTDIR\${PROGRAM}"
    ClearErrors
    CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-update-08"
    ${If} ${Errors}
      MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco. Backup del programma non riuscito."
      Abort
    ${EndIf}
  ${EndIf}
  ${If} ${FileExists} "$INSTDIR\${LEGACY_PROGRAM}"
    ClearErrors
    CopyFiles /SILENT "$INSTDIR\${LEGACY_PROGRAM}" "$INSTDIR\${LEGACY_PROGRAM}.before-update-08"
    ${If} ${Errors}
      MessageBox MB_OK|MB_ICONSTOP "Backup non riuscito. Chiudi tutte le istanze del gioco e riprova."
      Abort
    ${EndIf}
  ${EndIf}
  File "/oname=${PROGRAM}" "${EXE}"
  ${If} ${FileExists} "$INSTDIR\${LEGACY_PROGRAM}"
    File "/oname=${LEGACY_PROGRAM}" "${EXE}"
  ${EndIf}
  CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}"
  Delete "$INSTDIR\Gold-Prepara-Giocatori.exe"
  Delete "$INSTDIR\Prepara giocatori.lnk"
  Delete "$INSTDIR\add from downloaded database.exe"
  Delete "$INSTDIR\add from downloaded database.lnk"
  Delete "$INSTDIR\Pulisci ZIP.lnk"
  SetOutPath "$INSTDIR\game"
  ${If} ${FileExists} "$INSTDIR\game\add from downloaded database.exe"
    ClearErrors
    CopyFiles /SILENT "$INSTDIR\game\add from downloaded database.exe" "$INSTDIR\game\add from downloaded database.exe.before-update-08"
    ${If} ${Errors}
      MessageBox MB_OK|MB_ICONSTOP "Chiudi il preparatore prima di aggiornare."
      Abort
    ${EndIf}
  ${EndIf}
  File "/oname=add from downloaded database.exe" "${PREPARER}"
  CreateShortCut "$INSTDIR\game\Compatta pacchetto giocatori.lnk" "$INSTDIR\game\add from downloaded database.exe" "--compact"
  CreateShortCut "$INSTDIR\game\Pulisci file elaborati.lnk" "$INSTDIR\game\add from downloaded database.exe" "--prune"
  CreateShortCut "$INSTDIR\game\add from downloaded database.lnk" "$INSTDIR\game\add from downloaded database.exe"
  CreateShortCut "$INSTDIR\game\Pulisci ZIP.lnk" "$INSTDIR\game\add from downloaded database.exe" "--clean-zips"
  !insertmacro InstallPlayerTools
!ifdef SEASON_ZIP
  SetOutPath "$INSTDIR\game\Seasons"
  File "/oname=3.9.68.zip" "${SEASON_ZIP}"
!endif
SectionEnd
