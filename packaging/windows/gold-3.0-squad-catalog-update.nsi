!include "gold-club-catalog.nsh"
Target amd64-unicode
SetCompressor /SOLID lzma
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define PROGRAM "CM 01-02 Gold Edition.exe"
Name "CM 01/02 Gold Edition 3.0 - Database storico"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "3.0.0.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Database storico e catalogo regionale della Toscana"
VIAddVersionKey "FileVersion" "3.0.0"
VIAddVersionKey "LegalCopyright" "CM0102 Gold Edition"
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
 ${If} $INSTDIR == "$PROGRAMFILES64\CM 01-02 Gold Edition"
 ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "InstallLocation"
 ${If} $0 != ""
  StrCpy $INSTDIR $0
 ${EndIf}
 ${EndIf}
FunctionEnd
Function CheckInstallation
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\cm0102.exe"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella della Gold Edition completa e chiudi il gioco prima di aggiornare."
  Abort
 ${EndIf}
FunctionEnd
Section "Programma e correzione permanente del catalogo"
 Call CheckInstallation
 SetOutPath "$INSTDIR"
 ClearErrors
 CopyFiles /SILENT "$INSTDIR\${PROGRAM}" "$INSTDIR\${PROGRAM}.before-squad-catalog"
 ${If} ${Errors}
  MessageBox MB_OK|MB_ICONSTOP "Impossibile salvare il programma precedente. Chiudi il gioco e riprova."
  Abort
 ${EndIf}
 File "/oname=${PROGRAM}" "${EXE}"
 SetOutPath "$INSTDIR\game"
 File "/oname=add from downloaded database.exe" "${PREPARER}"
 CreateShortCut "$INSTDIR\game\Repair catalogue clubs.lnk" "$INSTDIR\game\add from downloaded database.exe" "--repair-clubs"
 !insertmacro InstallGoldClubCatalog
SectionEnd
