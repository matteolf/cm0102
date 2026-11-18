!include "gold-branding.nsh"
; Runtime plus corrected catalogue. Local decisions are merged by the helper;
; saved careers and chosen save directories are never touched.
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
!ifndef OUT_FILE
 !error "Give OUT_FILE"
!endif
Name "CM 01/02 Gold Edition - Aggiornamento 2.07 preview 11"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.7.11"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Aggiornamento Gold Edition 2.07 preview 11"
VIAddVersionKey "FileVersion" "2.0.7.11"
VIAddVersionKey "ProductVersion" "2.07 preview 11"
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
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella dell'installazione completa Gold Edition 2.0."
  Abort
 ${EndIf}
 ${IfNot} ${FileExists} "$INSTDIR\game\cm0102.exe"
  MessageBox MB_OK|MB_ICONSTOP "Mancano i file del gioco completo. Installa prima Gold Edition 2.0."
  Abort
 ${EndIf}
FunctionEnd
Section "Aggiornamento Gold Edition 2.07 preview 11"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-2.07-preview11"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup del programma non riuscito."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 Delete "$INSTDIR\${PROGRAM}.before-2.01"
 Delete "$INSTDIR\${PROGRAM}.before-2.02"
 Delete "$INSTDIR\${PROGRAM}.before-2.03"
 Delete "$INSTDIR\${PROGRAM}.before-2.04"
 Delete "$INSTDIR\${PROGRAM}.before-2.05"
 Delete "$INSTDIR\${PROGRAM}.before-2.06"
 Delete "$INSTDIR\${PROGRAM}.before-2.06-r2"
 Delete "$INSTDIR\${PROGRAM}.before-2.06-r3"
 Delete "$INSTDIR\${PROGRAM}.before-2.06-r4"
 Delete "$INSTDIR\${PROGRAM}.before-2.07-preview8"
 Delete "$INSTDIR\${PROGRAM}.before-2.07-preview9"
 Delete "$INSTDIR\${PROGRAM}.before-2.07-preview10"
 CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}"
 SetOutPath "$INSTDIR\game"
 File "/oname=add from downloaded database.exe" "${PREPARER}"
 CreateShortCut "$INSTDIR\game\add from downloaded database.lnk" "$INSTDIR\game\add from downloaded database.exe"
 ; Publish the immutable bundle selector last, after both generation files.
 SetOutPath "$INSTDIR\game\PlayerData\PlayerImports"
 File "${PLAYER_DATA}/catalog-${GENERATION}.dat"
 File "${PLAYER_DATA}/players-${GENERATION}.bin"
 File "${PLAYER_DATA}/current"
 Delete "$INSTDIR\game\PlayerData\PlayerImports\catalog-00066027229eb6b5.dat"
 Delete "$INSTDIR\game\PlayerData\PlayerImports\players-00066027229eb6b5.bin"
 Delete "$INSTDIR\game\PlayerData\PlayerImports\new-players.bin"
 Delete "$INSTDIR\game\PlayerData\PlayerImports\base-updates.bin"
 DetailPrint "Sincronizzazione database giocatori; correzioni locali conservate..."
 ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
 ${If} $0 != 0
  DetailPrint "Sincronizzazione rinviata: il gioco riprovera con l’account Windows corrente."
 ${EndIf}
 !insertmacro InstallGoldBranding
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion" "2.07 preview 11"
SectionEnd
