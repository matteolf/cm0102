Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
Name "CM 01/02 Gold Edition - Database storici, lotto 2"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.5.1.2"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Database storici 1900-1999, lotto 2"
VIAddVersionKey "FileVersion" "2.5.1.2"
VIAddVersionKey "LegalCopyright" "CM0102 Gold Edition"
Icon "${ICON}"
!define PROGRAM "CM 01-02 Gold Edition.exe"
!include "gold-finish.nsh"
; Keep this released installer reproducible when the default advances.
!define GOLD_HISTORICAL_DATA "../historical-club-rosters-lot2"
!define GOLD_HISTORICAL_GENERATION "7c28fa0bd59d3e49"
!define GOLD_HISTORICAL_PREVIOUS "c388b4bfea2c012a"
!include "historical-additions.nsh"
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckInstallation
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "Italian"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_OK|MB_ICONSTOP "Questo pacchetto richiede Windows a 64 bit."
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
 ${If} $1 != "2.5"
 ${AndIf} $1 != "2.5.1"
  MessageBox MB_OK|MB_ICONSTOP "Questo lotto dati richiede Gold Edition 2.5 oppure 2.5.1."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\add from downloaded database.exe"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona l'installazione completa di Gold Edition 2.5 o successiva. Chiudi gioco e preparatore prima di continuare."
  Abort
 ${EndIf}
FunctionEnd
Section "Database storici - Lotto 2"
 Call CheckInstallation
 !insertmacro InstallHistoricalPlayerAdditions
 SetOutPath "$INSTDIR\game\HistoricalResearch\Lotto-2-2026-11-27"
 File "../historical-club-rosters-lot2/Giocatori-aggiunti.csv"
 File "../historical-club-rosters-lot2/players.json"
 File "../historical-club-rosters-lot2/README.md"
 DetailPrint "Sincronizzazione giocatori: correzioni locali e salvataggi conservati."
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
 ${If} $0 != 0
  MessageBox MB_OK|MB_ICONEXCLAMATION "Dati copiati, sincronizzazione non completata. Avvia Importa giocatori e ripeti Prepara database prima di creare una partita."
 ${Else}
  !insertmacro CleanHistoricalPlayerAdditions
 ${EndIf}
SectionEnd
