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
Name "CM 01/02 Gold Edition - Aggiornamento 2.08 - Assistente in Tattiche"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.8.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Aggiornamento Gold Edition 2.08 - Assistente in Tattiche"
VIAddVersionKey "FileVersion" "2.0.8.0"
VIAddVersionKey "ProductVersion" "2.08 - Assistente in Tattiche"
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
 ${If} $1 != "2.07 preview 11"
 ${AndIf} $1 != "2.08"
  MessageBox MB_OK|MB_ICONSTOP "Questo file aggiunge soltanto il menu Assistente in Tattiche. Installa prima l'aggiornamento 2.07 preview 11, che contiene le modifiche precedenti."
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
Section "Aggiornamento Gold Edition 2.08 - Assistente in Tattiche"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-2.08"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup del programma non riuscito."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}"
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion" "2.08"
SectionEnd
