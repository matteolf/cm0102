Target amd64-unicode
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define PROGRAM "CM 01-02 Gold Edition.exe"
!define GOLD_UNINSTALL "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition"

!ifndef GOLD_BASE_VERSION
 !define GOLD_BASE_VERSION "2.6"
!endif
!ifndef GOLD_UPDATE_VERSION
 !define GOLD_UPDATE_VERSION "2.6.0.114"
!endif

Name "CM 01/02 Gold Edition ${GOLD_BASE_VERSION} - Aggiornamento ${REGION_NAME}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "${GOLD_UPDATE_VERSION}"
VIFileVersion "${GOLD_UPDATE_VERSION}"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Gold ${GOLD_BASE_VERSION} - Aggiornamento ${REGION_NAME}"
VIAddVersionKey "FileVersion" "${GOLD_UPDATE_VERSION}"
VIAddVersionKey "LegalCopyright" "CM0102 Gold Edition"
!ifdef ICON
 Icon "${ICON}"
!endif
!include "gold-finish.nsh"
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
  ReadRegStr $0 HKLM "${GOLD_UNINSTALL}" "InstallLocation"
  ${If} $0 != ""
   StrCpy $INSTDIR $0
  ${EndIf}
 ${EndIf}
FunctionEnd

Function CheckInstallation
 ReadRegStr $0 HKLM "${GOLD_UNINSTALL}" "DisplayVersion"
 ${If} $0 != "${GOLD_BASE_VERSION}"
 ${AndIf} $0 != "${GOLD_BASE_VERSION}.0"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima Gold Edition ${GOLD_BASE_VERSION} completa."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\Data\index.dat"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella di Gold Edition ${GOLD_BASE_VERSION}."
  Abort
 ${EndIf}
FunctionEnd

Section "Aggiornamento ${REGION_NAME}"
 Call CheckInstallation
!ifdef EXE
 SetOutPath "$INSTDIR"
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}.before-${REGION_ID}"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-${REGION_ID}"
  ${If} ${Errors}
   MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova. Il backup del programma non è riuscito."
   Abort
  ${EndIf}
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
!endif
!ifdef CLUBS
 SetOutPath "$INSTDIR\game\Seasons"
 ${If} ${FileExists} "$INSTDIR\game\Seasons\clubs.tsv"
 ${AndIfNot} ${FileExists} "$INSTDIR\game\Seasons\clubs.tsv.before-${REGION_ID}"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\game\Seasons\clubs.tsv" "$INSTDIR\game\Seasons\clubs.tsv.before-${REGION_ID}"
  ${If} ${Errors}
   MessageBox MB_OK|MB_ICONSTOP "Il backup degli elenchi delle squadre non è riuscito."
   Abort
  ${EndIf}
 ${EndIf}
 File "/oname=clubs.tsv" "${CLUBS}"
!endif
SectionEnd
