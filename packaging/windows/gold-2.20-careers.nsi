!include "gold-branding.nsh"
Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!ifndef CAREERS
 !define CAREERS "../historical-careers/careers.tsv"
!endif
Name "CM 01/02 Gold Edition - Aggiornamento 2.20"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.20.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Gold 2.20 - Carriere, Leggende e 1000 giocatori storici"
VIAddVersionKey "FileVersion" "2.0.20.0"
VIAddVersionKey "ProductVersion" "2.20"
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
 ${If} $1 != "2.19"
 ${AndIf} $1 != "2.20"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima Gold Edition 2.19 nella stessa cartella."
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
Section "Aggiornamento Gold Edition 2.20"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-2.20"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup non riuscito."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}"
 SetOutPath "$INSTDIR\game"
 File "/oname=add from downloaded database.exe" "${PREPARER}"
 SetOutPath "$INSTDIR\game\EarlyFootballImports"
 File "../early-football-1000/EarlyFootballImports/catalog-${GENERATION}.dat"
 File "../early-football-1000/EarlyFootballImports/players-${GENERATION}.bin"
 File "../early-football-1000/EarlyFootballImports/current"
 File "../early-football-1000/manifest.json"
 SetOutPath "$INSTDIR\game\HistoricalCareers"
 File "/oname=careers.tsv" "${CAREERS}"
 File "../historical-careers/manifest.json"
 DetailPrint "Sincronizzazione dei giocatori: decisioni locali conservate, CSV errori invariato."
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
 ${If} $0 != 0
  DetailPrint "Sincronizzazione rinviata al prossimo avvio con l'account Windows corrente."
 ${EndIf}
 !insertmacro InstallGoldBranding
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion" "2.20"
SectionEnd
