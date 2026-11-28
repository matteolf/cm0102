Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
Name "CM 01/02 Gold Edition - Dati carriere 2.5.2 r4"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.5.2.1"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Gold 2.5.2 - Date trasferimenti iniziali - dati r4"
VIAddVersionKey "FileVersion" "2.5.2.1"
VIAddVersionKey "ProductVersion" "2.5.2"
VIAddVersionKey "LegalCopyright" "CM0102 Gold Edition"
Icon "${ICON}"
!define PROGRAM "CM 01-02 Gold Edition.exe"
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
 ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "InstallLocation"
 ${If} $0 != ""
  StrCpy $INSTDIR $0
 ${EndIf}
FunctionEnd
Function CheckInstallation
 ReadRegStr $1 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion"
 ${If} $1 != "2.5.2"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima Gold Edition 2.5.2 nella stessa cartella."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella di Gold Edition."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\game\cm0102.exe"
  MessageBox MB_OK|MB_ICONSTOP "Mancano i file del gioco completo."
  Abort
 ${EndIf}
FunctionEnd
Section "Date carriere storiche"
 Call CheckInstallation
 SetOutPath "$INSTDIR\game\HistoricalCareers"
 ${If} ${FileExists} "$OUTDIR\careers.tsv"
 ${AndIfNot} ${FileExists} "$OUTDIR\careers.tsv.before-date-rules-4"
  ClearErrors
  CopyFiles /SILENT "$OUTDIR\careers.tsv" "$OUTDIR\careers.tsv.before-date-rules-4"
  ${If} ${Errors}
   MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup carriere non riuscito."
   Abort
  ${EndIf}
 ${EndIf}
 File "/oname=careers.tsv" "${CAREERS}"
 File "/oname=manifest.json" "../early-football-1900-1910/HistoricalCareers/manifest.json"
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "HistoricalCareerDateRules" "4"
SectionEnd
