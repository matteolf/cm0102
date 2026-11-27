Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
Name "CM 01/02 Gold Edition - Rose del 1902"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.5.1.5"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Rose storiche del 1902"
VIAddVersionKey "FileVersion" "2.5.1.5"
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
  MessageBox MB_OK|MB_ICONSTOP "Le rose 1902 richiedono Gold Edition 2.5 oppure 2.5.1."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\add from downloaded database.exe"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella di Gold Edition. Chiudi gioco e preparatore prima di continuare."
  Abort
 ${EndIf}
FunctionEnd

Section "Rose del 1902"
 Call CheckInstallation
 SetOutPath "$INSTDIR\game\HistoricalResearch\Rose-1902"
 File "${ROSTER_DATA}/Rose-1902.csv"
 File "${ROSTER_DATA}/players.json"
 File "${ROSTER_DATA}/manifest.json"
 File "../historical-rosters-1902/README.md"
 ${If} ${FileExists} "$INSTDIR\game\HistoricalClubs\clubs.tsv"
 ${AndIfNot} ${FileExists} "$OUTDIR\clubs.pre-1902.tsv"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\game\HistoricalClubs\clubs.tsv" "$OUTDIR\clubs.pre-1902.tsv"
  IfErrors backup_failed
 ${EndIf}
 ${If} ${FileExists} "$INSTDIR\game\HistoricalCareers\careers.tsv"
 ${AndIfNot} ${FileExists} "$OUTDIR\careers.pre-1902.tsv"
  ClearErrors
  CopyFiles /SILENT "$INSTDIR\game\HistoricalCareers\careers.tsv" "$OUTDIR\careers.pre-1902.tsv"
  IfErrors backup_failed
 ${EndIf}
 SetOutPath "$INSTDIR\game\HistoricalClubs"
 File "${ROSTER_DATA}/HistoricalClubs/clubs.tsv"
 SetOutPath "$INSTDIR\game\HistoricalCareers"
 File "${ROSTER_DATA}/HistoricalCareers/careers.tsv"
 SetOutPath "$INSTDIR\game\EarlyFootballImports"
 File "../historical-club-rosters-lot3/EarlyFootballImports/catalog-c8c99df931159729.dat"
 File "../historical-club-rosters-lot3/EarlyFootballImports/players-c8c99df931159729.bin"
 File "${ROSTER_DATA}/EarlyFootballImports/catalog-${GENERATION}.dat"
 File "${ROSTER_DATA}/EarlyFootballImports/players-${GENERATION}.bin"
 File "${ROSTER_DATA}/EarlyFootballImports/current"
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
 ${If} $0 != 0
  MessageBox MB_OK|MB_ICONEXCLAMATION "Dati copiati, sincronizzazione non completata. Ripeti Prepara database prima di creare una partita."
 ${EndIf}
 Goto complete
 backup_failed:
  MessageBox MB_OK|MB_ICONSTOP "Impossibile salvare una copia delle tabelle storiche presenti. Libera spazio o controlla i permessi della cartella Gold."
  Abort
 complete:
SectionEnd
