; Standalone update for an existing Gold Edition 3.3 installation.
; The data directories and saved careers are never replaced wholesale.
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
!define PROGRAM "CM 01-02 Gold Edition.exe"
!define PREP "add from downloaded database.exe"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition"
Name "Gold Edition 3.3 - Mercato AI, Recupero Giocatori e Giovanili"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\CM 01-02 Gold Edition"
RequestExecutionLevel admin
VIProductVersion "3.3.0.3"
VIAddVersionKey "ProductName" "CM 01/02 Gold Edition"
VIAddVersionKey "FileDescription" "Offerte mercato AI, recupero giocatori, giovanili e catalogo"
VIAddVersionKey "FileVersion" "3.3.0.3"
VIAddVersionKey "LegalCopyright" "Gold Edition"
!define MUI_ABORTWARNING
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckInstallation
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "Italian"

Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_OK|MB_ICONSTOP "Richiede Windows a 64 bit." /SD IDOK
  Abort
 ${EndIf}
 SetRegView 64
 ${If} $INSTDIR == "$PROGRAMFILES64\CM 01-02 Gold Edition"
  ReadRegStr $0 HKLM "${KEY}" "InstallLocation"
  ${If} $0 != ""
   StrCpy $INSTDIR $0
  ${EndIf}
 ${EndIf}
FunctionEnd

Function CheckInstallation
 ${IfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
 ${OrIfNot} ${FileExists} "$INSTDIR\game\cm0102.exe"
  MessageBox MB_OK|MB_ICONSTOP "Seleziona la cartella di Gold Edition 3.3. Chiudi il gioco e lo strumento importazione." /SD IDOK
  Abort
 ${EndIf}
FunctionEnd

; Each backup is kept on repeated installation. No save files are touched.
!macro BackupFile PATH
 ${If} ${FileExists} "${PATH}"
 ${AndIfNot} ${FileExists} "${PATH}.before-recovery-3.3.0.3"
  ClearErrors
  CopyFiles /SILENT "${PATH}" "${PATH}.before-recovery-3.3.0.3"
  ${If} ${Errors}
   SetErrorLevel 1
   MessageBox MB_OK|MB_ICONSTOP "Backup non riuscito. Chiudi il gioco e riprova." /SD IDOK
   Abort
  ${EndIf}
 ${EndIf}
!macroend

Section "Aggiornamento"
 Call CheckInstallation
 !insertmacro BackupFile "$INSTDIR\${PROGRAM}"
 !insertmacro BackupFile "$INSTDIR\game\${PREP}"
 !insertmacro BackupFile "$INSTDIR\game\catalog-club-aliases.tsv"
 !insertmacro BackupFile "$INSTDIR\game\HistoricalClubs\clubs.tsv"
 ClearErrors
 SetOutPath "$INSTDIR"
 File "/oname=${PROGRAM}" "${EXE}"
 SetOutPath "$INSTDIR\game"
 File "/oname=${PREP}" "${PREPARER}"
 File "../catalog-club-aliases.tsv"
 ${If} ${Errors}
  SetErrorLevel 2
  MessageBox MB_OK|MB_ICONSTOP "Aggiornamento non completato. Chiudi il gioco e riprova. I backup sono conservati." /SD IDOK
  Abort
 ${EndIf}
 ; Register verified names additively: keep all extra/local clubs.
 InitPluginsDir
 SetOutPath "$PLUGINSDIR"
 File "/oname=academy-clubs.tsv" "../early-football-1900-1910/HistoricalClubs/clubs.tsv"
 CreateDirectory "$INSTDIR\game\HistoricalClubs"
 SetOutPath "$INSTDIR\game"
 ClearErrors
 ExecWait '"$INSTDIR\game\${PREP}" --merge-historical-clubs "$PLUGINSDIR\academy-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
 ${If} ${Errors}
 ${OrIf} $0 != 0
  SetErrorLevel 3
  MessageBox MB_OK|MB_ICONSTOP "Unione del catalogo non riuscita. Il backup e i salvataggi sono conservati." /SD IDOK
  Abort
 ${EndIf}
 ; No broad automatic repair of existing saved careers or user databases.
 CreateShortCut "$INSTDIR\game\Repair catalogue clubs.lnk" "$INSTDIR\game\${PREP}" "--repair-clubs"
 SetOutPath "$INSTDIR"
SectionEnd
