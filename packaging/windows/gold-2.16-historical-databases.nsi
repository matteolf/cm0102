!include "gold-branding.nsh"
; Binary-only update for the full Gold Edition installation. No player data,
; settings, saved games or personal archives are removed or moved.
Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!ifndef EXE
 !error "Give EXE"
!endif
!ifndef PREPARER
 !error "Give PREPARER"
!endif
!ifndef HIST_DATA
 !error "Give HIST_DATA"
!endif
!ifndef GENERATION
 !error "Give GENERATION"
!endif
!ifndef OUT_FILE
 !error "Give OUT_FILE"
!endif
Name "CM 01/02 Gold Edition - Aggiornamento 2.16 - Database storici e data 1900-2026"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.16.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Aggiornamento Gold Edition 2.16 - Database storici e data 1900-2026"
VIAddVersionKey "FileVersion" "2.0.16.0"
VIAddVersionKey "ProductVersion" "2.16 - Database storici e data 1900-2026"
!ifdef ICON
 Icon "${ICON}"
!endif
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
 ${If} $1 != "2.15"
 ${AndIf} $1 != "2.16"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima l'aggiornamento Gold 2.15 nella stessa cartella."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella dell'installazione completa Gold Edition 2.0."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\game\cm0102.exe"
  MessageBox MB_OK|MB_ICONSTOP "Mancano i file del gioco completo. Installa prima Gold Edition 2.0."
  Abort
 ${EndIf}
FunctionEnd
Section "Aggiornamento Gold Edition 2.16 - Database storici e data 1900-2026"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-2.16"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup del programma non riuscito."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}"
 SetOutPath "$INSTDIR\game"
 File "/oname=add from downloaded database.exe" "${PREPARER}"
 SetOutPath "$INSTDIR\game\HistoricalDatabases"
 File "../historical-worlds/1965-66.zip"
 File "../historical-worlds/1970-71.zip"
 File "../historical-worlds/1984-85.zip"
 File "../historical-worlds/1993-94.zip"
 File "../historical-worlds/1998-99.zip"
 File "/oname=manifest.json" "../historical-worlds/manifest.json"
 SetOutPath "$INSTDIR\game\HistoricalImports"
 File "${HIST_DATA}/catalog-${GENERATION}.dat"
 File "${HIST_DATA}/players-${GENERATION}.bin"
 File "${HIST_DATA}/current"
 DetailPrint "Sincronizzazione giocatori storici: correzioni ed eliminazioni locali conservate..."
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
 ${If} $0 != 0
  DetailPrint "Sincronizzazione rinviata: il gioco riprovera con l'account Windows corrente."
 ${EndIf}
 !insertmacro InstallGoldBranding
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion" "2.16"
SectionEnd
