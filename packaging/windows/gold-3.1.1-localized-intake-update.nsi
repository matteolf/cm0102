Target amd64-unicode
Unicode true
RequestExecutionLevel admin
SilentInstall silent
Name "Gold Edition 3.1.1 - Correzione giocatori storici"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
VIProductVersion "3.1.1.0"
VIFileVersion "3.1.1.0"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Gold Edition 3.1.1 - Correzione giocatori storici"
VIAddVersionKey "FileVersion" "3.1.1"
VIAddVersionKey "LegalCopyright" "CM0102 Gold Edition"

!include "LogicLib.nsh"
!define PROGRAM "CM 01-02 Gold Edition.exe"

Function .onInit
  SetRegView 64
  ${If} $INSTDIR == "$PROGRAMFILES64\CM 01-02 Gold Edition"
    ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition" "InstallLocation"
    ${If} $0 != ""
      StrCpy $INSTDIR $0
    ${EndIf}
  ${EndIf}
FunctionEnd

Section
  ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
    SetErrorLevel 2
    Quit
  ${EndIf}
  SetOutPath "$INSTDIR"
  SetOverwrite on
  ClearErrors
  File "/oname=${PROGRAM}" "${EXE}"
  ${If} ${Errors}
    SetErrorLevel 3
    Quit
  ${EndIf}
SectionEnd
