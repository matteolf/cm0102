; The complete offline setup exceeds GitHub's per-file Git limit. The delivery
; branch holds five data pieces and this small launcher; GitHub serves it as
; one ZIP. No network request occurs during installation.
!ifndef OUT_FILE
!error "Give OUT_FILE"
!endif
Unicode true
ManifestDPIAware true
RequestExecutionLevel admin
SilentInstall silent
Name "CM 01/02 Gold Edition Setup"
OutFile "${OUT_FILE}"
!include "LogicLib.nsh"
Section
  InitPluginsDir
  StrCpy $0 1
  ${DoWhile} $0 <= 5
    ${IfNot} ${FileExists} "$EXEDIR\data\Gold-Edition.00$0"
      MessageBox MB_OK|MB_ICONSTOP "Extract the whole downloaded ZIP, then start Setup.exe. Missing data\Gold-Edition.00$0."
      SetErrorLevel 2
      Quit
    ${EndIf}
    IntOp $0 $0 + 1
  ${Loop}
  ExecWait '"$SYSDIR\cmd.exe" /D /C copy /B /Y "$EXEDIR\data\Gold-Edition.001"+"$EXEDIR\data\Gold-Edition.002"+"$EXEDIR\data\Gold-Edition.003"+"$EXEDIR\data\Gold-Edition.004"+"$EXEDIR\data\Gold-Edition.005" "$PLUGINSDIR\Gold-Edition-Setup.exe" >nul' $0
  ${If} $0 != 0
    MessageBox MB_OK|MB_ICONSTOP "Cannot prepare the complete setup. Check available space in the temporary folder."
    SetErrorLevel 3
    Quit
  ${EndIf}
  ; Pass the path through the environment rather than interpolating a user's
  ; folder into PowerShell code. Validate all pieces before running the result.
  System::Call 'kernel32::SetEnvironmentVariableW(w "GOLD_COMPLETE_SETUP", w "$PLUGINSDIR\Gold-Edition-Setup.exe") i.r0'
  ExecWait `"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "if ((Get-FileHash -LiteralPath $$env:GOLD_COMPLETE_SETUP -Algorithm SHA256).Hash -ne 'e4b020181126309431faab9b011bc6d6fd25873a479e685adaf4833862e65f98') { exit 1 }"` $0
  ${If} $0 != 0
    MessageBox MB_OK|MB_ICONSTOP "The setup data is incomplete or damaged. Download and extract the ZIP again."
    SetErrorLevel 4
    Quit
  ${EndIf}
  ExecWait '"$PLUGINSDIR\Gold-Edition-Setup.exe"' $0
  SetErrorLevel $0
SectionEnd
