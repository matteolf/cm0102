; Update-only installer: requires a complete existing Gold Edition installation.
!ifndef EXE
  !error "Give EXE"
!endif
!ifndef OUT_FILE
  !error "Give OUT_FILE"
!endif
; By default use the pack made beside EXE by the historical_intake_pack target.
; The update must carry its input; an executable alone cannot read SQLite/ZIPs.
!ifndef INTAKE_PACK
  !define INTAKE_PACK "${__FILEDIR__}\..\..\build-win\Seasons\historical-intake.bin"
!endif
Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define PROGRAM "CM 01-02 Bosman Edition.exe"
Name "Gold Edition - Experimental extended rosters update"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Bosman Edition"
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
  ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102BosmanEdition" "InstallLocation"
  ${If} $0 != ""
    StrCpy $INSTDIR $0
  ${EndIf}
FunctionEnd
Function CheckInstallation
  ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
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
Section "Experimental roster update"
  Call CheckInstallation
  SetOutPath "$INSTDIR"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-roster-update"
  ${If} ${Errors}
    MessageBox MB_OK|MB_ICONSTOP "Could not back up the current program. Close the game and try again."
    Abort
  ${EndIf}
  File "/oname=${PROGRAM}" "${EXE}"
  SetOutPath "$INSTDIR\game\Seasons"
  File "/oname=historical-intake.bin" "${INTAKE_PACK}"
SectionEnd
