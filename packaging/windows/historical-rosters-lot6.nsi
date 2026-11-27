Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
Name "CM 01/02 Gold Edition - Database storici, sesto lotto da ${LOT_COUNT}, revisione club"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.5.2.11"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Database storici 1900-1999, sesto lotto da ${LOT_COUNT}, revisione club"
VIAddVersionKey "FileVersion" "2.5.2.11"
VIAddVersionKey "LegalCopyright" "CM0102 Gold Edition"
Icon "${ICON}"
!define PROGRAM "CM 01-02 Gold Edition.exe"
!include "gold-finish.nsh"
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
 ${AndIf} $1 != "2.5.2"
  MessageBox MB_OK|MB_ICONSTOP "Questo lotto dati richiede Gold Edition 2.5, 2.5.1 oppure 2.5.2."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\Data\index.dat"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona l'installazione completa di Gold Edition 2.5 o successiva. Chiudi gioco e preparatore prima di continuare."
  Abort
 ${EndIf}
FunctionEnd
Section "Database storici - Sesto lotto da ${LOT_COUNT}"
 Call CheckInstallation
 SetOutPath "$INSTDIR\game\HistoricalResearch\Lotto-${LOT_COUNT}-6"
 File "${HISTORICAL_DATA}/Giocatori-aggiunti.csv"
 File "${HISTORICAL_DATA}/Assegnazioni-club.csv"
 File "${HISTORICAL_DATA}/players.json"
 File "${HISTORICAL_DATA}/manifest.json"
 File "${HISTORICAL_DATA}/README.md"
 File "${HISTORICAL_DATA}/HistoricalClubs/clubs.tsv"
 SetOutPath "$OUTDIR\IndependentHistoricalImports"
 File "${HISTORICAL_DATA}/EarlyFootballImports/catalog-${GENERATION}.dat"
 File "${HISTORICAL_DATA}/EarlyFootballImports/players-${GENERATION}.bin"
 File "${HISTORICAL_DATA}/EarlyFootballImports/current"
 File "${HISTORICAL_DATA}/EarlyFootballImports/factory-previous"
 File "${HISTORICAL_DATA}/EarlyFootballImports/catalog-${PREVIOUS_LOT}.dat"
 StrCpy $1 "$OUTDIR"
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File "/oname=lot-import.exe" "${IMPORTER}"
 CreateDirectory "$INSTDIR\game\HistoricalClubs"
 ClearErrors
 ExecWait '"$PLUGINSDIR\lot-import.exe" --merge-historical-clubs "$1\..\clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  MessageBox MB_OK|MB_ICONSTOP "Registro dei club non aggiornato. Chiudi il gioco e riprova."
  Abort
 ${EndIf}
 DetailPrint "Importazione dei giocatori e aggiornamento delle assegnazioni."
 ClearErrors
 ExecWait '"$PLUGINSDIR\lot-import.exe" --sync-independent-historical "$1" "$INSTDIR\game\Data"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  MessageBox MB_OK|MB_ICONSTOP "Importazione non completata. Chiudi il gioco, controlla lo spazio disponibile e riprova."
  Abort
 ${EndIf}
SectionEnd
