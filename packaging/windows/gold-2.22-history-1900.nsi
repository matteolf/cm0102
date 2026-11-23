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
Name "CM 01/02 Gold Edition - Dati storici 1900-1910"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.20.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Gold 2.22 - 338 giocatori Italia e Uruguay"
VIAddVersionKey "FileVersion" "2.0.20.0"
VIAddVersionKey "ProductVersion" "2.22"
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
 ${If} $1 != "2.22"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima Gold Edition 2.22 nella stessa cartella."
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
Section "Giocatori storici 1900-1910"
 Call CheckInstallation
 SetOutPath "$INSTDIR\game\EarlyFootballImports"
 File "../early-football-1900-1910/EarlyFootballImports/catalog-7594ec22d21015f6.dat"
 File "../early-football-1900-1910/EarlyFootballImports/players-7594ec22d21015f6.bin"
 File "/oname=current" "../early-football-1900-1910/original-current"
 File "/oname=manifest.json" "../early-football-1900-1910/original-manifest.json"
 SetOutPath "$INSTDIR\game\HistoricalClubs"
 File "../early-football-1900-1910/HistoricalClubs/clubs.tsv"
 File "../early-football-1900-1910/HistoricalClubs/manifest.json"
 SetOutPath "$INSTDIR\game\HistoricalCareers"
 File "/oname=careers.tsv" "${CAREERS}"
 File "../early-football-1900-1910/HistoricalCareers/manifest.json"
 DetailPrint "Sincronizzazione giocatori; modifiche locali e CSV conservati."
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
 ${If} $0 != 0
  DetailPrint "Sincronizzazione rinviata al prossimo avvio con l'account Windows corrente."
 ${EndIf}
SectionEnd
