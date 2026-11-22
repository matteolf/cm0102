!include "gold-branding.nsh"
; Add-only early-football data update. Local decisions, saves and previous bundles remain authoritative.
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
Name "CM 01/02 Gold Edition - Aggiornamento 2.19 - Titolo leggibile e caricamento club"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "2.0.19.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Aggiornamento Gold Edition 2.19 - Titolo leggibile e caricamento club"
VIAddVersionKey "FileVersion" "2.0.19.0"
VIAddVersionKey "ProductVersion" "2.19 - Titolo leggibile e caricamento club"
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
 ${If} $1 != "2.18"
 ${AndIf} $1 != "2.19"
  MessageBox MB_OK|MB_ICONSTOP "Installa prima l'aggiornamento Gold 2.18 nella stessa cartella."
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
Section "Aggiornamento Gold Edition 2.19 - Titolo leggibile e caricamento club"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-2.19"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova: backup del programma non riuscito."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}"
 WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "DisplayVersion" "2.19"
SectionEnd
