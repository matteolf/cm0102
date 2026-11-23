Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
Name "CM 01/02 Gold Edition - Aggiornamento 2.23"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.23.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Gold 2.23 - Valutazioni storiche e infortuni"
VIAddVersionKey "FileVersion" "2.0.23.0"
VIAddVersionKey "ProductVersion" "2.23"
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
 ${If} $1 != "2.22"
 ${AndIf} $1 != "2.23"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima Gold Edition 2.22 nella stessa cartella."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella di Gold Edition."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\game\EarlyFootballImports\players-7594ec22d21015f6.bin"
 ${AndIfNot} ${FileExists} "$INSTDIR\game\EarlyFootballImports\players-1c504f6ddf0bd6df.bin"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima il pacchetto Italia e Uruguay 1900-1910 per Gold 2.22."
  Abort
 ${EndIf}
FunctionEnd
Section "Gold Edition 2.23"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-2.23"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup non riuscito."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 SetOutPath "$INSTDIR\game"
 File "/oname=add from downloaded database.exe" "${PREPARER}"
 SetOutPath "$INSTDIR\game\EarlyFootballImports"
 File "../early-football-1900-1910/EarlyFootballImports/catalog-7594ec22d21015f6.dat"
 File "../early-football-1900-1910/EarlyFootballImports/players-7594ec22d21015f6.bin"
 File "../early-football-1900-1910/EarlyFootballImports/catalog-1c504f6ddf0bd6df.dat"
 File "../early-football-1900-1910/EarlyFootballImports/players-1c504f6ddf0bd6df.bin"
 File "../early-football-1900-1910/EarlyFootballImports/current"
 File "../early-football-1900-1910/manifest.json"
 DetailPrint "Correzione dei profili predefiniti; modifiche manuali conservate."
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
 ${If} $0 != 0
  MessageBox MB_OK|MB_ICONEXCLAMATION "Sincronizzazione non completata. Avvia add from downloaded database dal gioco prima di creare la nuova partita."
 ${EndIf}
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion" "2.23"
SectionEnd
