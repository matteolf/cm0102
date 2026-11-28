Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define PROGRAM "CM 01-02 Gold Edition.exe"
!define GOLD_UNINSTALL "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition"

Name "CM 01/02 Gold Edition 2.6 - Aggiornamento anteprima PR 105"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.6.0.105"
VIFileVersion "2.6.0.105"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Gold 2.6 - Aggiornamento anteprima PR 105"
VIAddVersionKey "FileVersion" "2.6.0.105"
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
 ${If} $0 != "2.6"
 ${AndIf} $0 != "2.6.0"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima Gold Edition 2.6 completa."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\Data\index.dat"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\add from downloaded database.exe"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella di Gold Edition 2.6."
  Abort
 ${EndIf}
FunctionEnd

Section "Aggiornamento anteprima PR 105"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}.before-pr105-preview"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-pr105-preview"
  ${If} ${Errors}
   MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova. Il backup del programma non è riuscito."
   Abort
  ${EndIf}
 ${EndIf}
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File "/oname=gold-oceania-clubs.tsv" "../oceania/clubs.tsv"
 CreateDirectory "$INSTDIR\game\HistoricalClubs"
 ClearErrors
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --merge-historical-clubs "$PLUGINSDIR\gold-oceania-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  MessageBox MB_OK|MB_ICONSTOP "Il registro dei club non è stato aggiornato."
  Abort
 ${EndIf}
 SetOutPath "$INSTDIR"
 File "/oname=${PROGRAM}" "${EXE}"
SectionEnd
