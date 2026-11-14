; Update-only installer: requires a complete existing Gold Edition installation.
!ifndef EXE
  !error "Give EXE"
!endif
!ifndef OUT_FILE
  !error "Give OUT_FILE"
!endif
; ZIPs are imported manually from the start screen and stored in the user database.
!ifndef NICKS_TACTICS
  !define NICKS_TACTICS "../nicks-tactics"
!endif
Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define PROGRAM "CM 01-02 Gold Edition.exe"
!define LEGACY_PROGRAM "CM 01-02 Bosman Edition.exe"
!ifndef UPDATE_NAME
  !define UPDATE_NAME "Gold Edition - Aggiornamento"
!endif
Name "${UPDATE_NAME}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckInstallation
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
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
Section "Gold Edition update"
  Call CheckInstallation
  SetOutPath "$INSTDIR"
  ClearErrors
  ${If} ${FileExists} "$INSTDIR\${PROGRAM}"
    CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-roster-update"
  ${Else}
    CopyFiles /SILENT "$INSTDIR\${LEGACY_PROGRAM}" "$INSTDIR\${LEGACY_PROGRAM}.before-roster-update"
  ${EndIf}
  ${If} ${Errors}
    MessageBox MB_OK|MB_ICONSTOP "Could not back up the current program. Close the game and try again."
    Abort
  ${EndIf}
  File "/oname=${PROGRAM}" "${EXE}"
  SetOutPath "$INSTDIR\game\NicksPatcher\AI"
  File /r "${NICKS_TACTICS}/*"
  SetOutPath "$INSTDIR"
!ifdef SEASON_ZIP
  SetOutPath "$INSTDIR\game\Seasons"
  File "/oname=3.9.68.zip" "${SEASON_ZIP}"
!endif
SectionEnd
