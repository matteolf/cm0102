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
!ifndef OUT_FILE
 !error "Give OUT_FILE"
!endif
Name "CM 01/02 Gold Edition - Aggiornamento 2.11 - Menu Azioni e rosa assistente"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.11.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Aggiornamento Gold Edition 2.11 - Menu Azioni e rosa assistente"
VIAddVersionKey "FileVersion" "2.0.11.0"
VIAddVersionKey "ProductVersion" "2.11 - Menu Azioni e rosa assistente"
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
 ${If} $1 != "2.10"
 ${AndIf} $1 != "2.11"
  MessageBox MB_OK|MB_ICONSTOP "Questo file aggiorna il menu Azioni e la rosa dell'assistente. Installa prima l'aggiornamento 2.10."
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
Section "Aggiornamento Gold Edition 2.11 - Menu Azioni e rosa assistente"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-2.11"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup del programma non riuscito."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}"
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion" "2.11"
SectionEnd
