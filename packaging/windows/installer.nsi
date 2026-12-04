!include "gold-branding.nsh"
!include "player-data.nsh"
!include "historical-additions.nsh"
; The Windows installer of CM 01/02: Gold Edition (NSIS 3, made on the Mac with makensis).
; packaging/windows/windows.cmake runs it with these defines:
;   VERSION   the project version, for example 1.0.0
;   EXE       the 64-bit cm0102_recomp.exe
;   GAME_DIR  the folder of the clean files (cm0102.exe, Data, Pictures and the rest)
;   OUT_FILE  the setup exe to write
;   ICON      optional: the original's ball icon (tools/icon/make_icons.py), for the setup exe
;
; Layout: $INSTDIR holds the program and the uninstaller, $INSTDIR\game the clean files. The program
; finds the game folder beside itself. Saves go to %APPDATA%\cm0102. An update keeps them. The
; uninstaller never deletes them and never asks.

!ifndef VERSION
  !error "Give VERSION with -DVERSION=..."
!endif
!ifndef EXE
  !error "Give EXE with -DEXE=..."
!endif
!ifndef GAME_DIR
  !error "Give GAME_DIR with -DGAME_DIR=..."
!endif
!ifndef OUT_FILE
  !error "Give OUT_FILE with -DOUT_FILE=..."
!endif
!if "${GAME_DIR}" == ""
  !error "Set CM0102_GAME_DIR to the folder of the clean files"
!endif

!ifndef NICKS_TACTICS
  !define NICKS_TACTICS "../nicks-tactics"
!endif
Unicode true
!ifndef GOLD_SETUP_COMPRESSOR
 !define GOLD_SETUP_COMPRESSOR lzma
!endif
SetCompressor /SOLID ${GOLD_SETUP_COMPRESSOR}
ManifestDPIAware true

!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!include "${__FILEDIR__}/player-tools.nsh"

!define PRODUCT "CM 01/02: Gold Edition"
; Gold Edition is the visible name for new installs. Legacy saves/settings keep their stable data folder.
!define FILE_NAME "CM 01-02 Gold Edition"
!define LEGACY_PROGRAM "CM 01-02 Bosman Edition.exe"
!define PROGRAM "${FILE_NAME}.exe"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102GoldEdition"
!define APP_KEY "Software\CM0102GoldEdition"

!ifndef DISPLAY_VERSION
 !define DISPLAY_VERSION "${VERSION}"
!endif
Name "${PRODUCT}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\${FILE_NAME}"
RequestExecutionLevel admin
BrandingText "${PRODUCT} ${DISPLAY_VERSION}"

VIProductVersion "${VERSION}.0"
VIFileVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "${PRODUCT}"
VIAddVersionKey /LANG=1033 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "FileDescription" "${PRODUCT} ${VERSION} Setup"
VIAddVersionKey /LANG=1033 "Comments" "An unofficial port of Championship Manager 01/02"
VIAddVersionKey /LANG=1033 "LegalCopyright" "An unofficial fan project"

!ifdef ICON
  !define MUI_ICON "${ICON}"
  !define MUI_UNICON "${ICON}"
!endif
!define MUI_ABORTWARNING
!include "gold-finish.nsh"

!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckFolder
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!define MUI_FINISHPAGE_TEXT "${PRODUCT} is removed.$\r$\n$\r$\nYour saved games and settings stay in:$\r$\n$APPDATA\cm0102$\r$\n$\r$\nThe uninstaller does not delete them. Delete that folder yourself to remove them."
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "Italian"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "${PRODUCT} needs 64-bit Windows."
    Abort
  ${EndIf}
  SetRegView 64
  ; An upgrade goes to the folder of the earlier install, also when the player chose it. A folder
  ; given with /D= on the command line wins.
  ${If} $INSTDIR == "$PROGRAMFILES64\${FILE_NAME}"
    ReadRegStr $0 HKLM "${UNINSTALL_KEY}" "InstallLocation"
    ${If} $0 != ""
      StrCpy $INSTDIR $0
    ${EndIf}
  ${EndIf}
FunctionEnd



; A folder with a "game" folder and no program of ours holds somebody else's files.
Function CheckFolder
  ${If} ${FileExists} "$INSTDIR\game"
  ${AndIfNot} ${FileExists} "$INSTDIR\${PROGRAM}"
  ${AndIfNot} ${FileExists} "$INSTDIR\${LEGACY_PROGRAM}"
    MessageBox MB_OK|MB_ICONSTOP "This folder already holds a folder called $\"game$\". Choose another folder." /SD IDOK
    Abort
  ${EndIf}
FunctionEnd

Function un.onInit
  SetRegView 64
FunctionEnd

Section "Install"
  ; A silent install skips the folder page, so check here too.
  Call CheckFolder

  ; Install over the shipped files only. Never erase the game directory:
  ; it may contain user ZIPs, exports or saves in a selected local folder.
  SetOutPath "$INSTDIR"
  File "/oname=${PROGRAM}" "${EXE}"
  SetOutPath "$INSTDIR\game\NicksPatcher\AI"
  File /r "${NICKS_TACTICS}/*"
  SetOutPath "$INSTDIR"

  SetOutPath "$INSTDIR\game"
  File /r /x HistoricalClubs /x HistoricalCareers "${GAME_DIR}/*"
  !insertmacro InstallGoldBranding
!if /FileExists "${GAME_DIR}/HistoricalCareers/careers.tsv"
  SetOutPath "$INSTDIR\game\HistoricalCareers"
  ${If} ${FileExists} "$OUTDIR\careers.tsv"
  ${AndIfNot} ${FileExists} "$OUTDIR\careers.tsv.before-2.6"
    ClearErrors
    CopyFiles /SILENT "$OUTDIR\careers.tsv" "$OUTDIR\careers.tsv.before-2.6"
    ${If} ${Errors}
      MessageBox MB_OK|MB_ICONSTOP "Chiudi il gioco e riprova. Il backup delle carriere non è riuscito."
      Abort
    ${EndIf}
  ${EndIf}
  File "${GAME_DIR}/HistoricalCareers/*"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "HistoricalCareerDateRules" "4"
!endif
!ifdef PREPARER
  Delete "$INSTDIR\Gold-Prepara-Giocatori.exe"
  Delete "$INSTDIR\Prepara giocatori.lnk"
  Delete "$INSTDIR\add from downloaded database.exe"
  Delete "$INSTDIR\add from downloaded database.lnk"
  Delete "$INSTDIR\Pulisci ZIP.lnk"
  SetOutPath "$INSTDIR\game"
  File "/oname=add from downloaded database.exe" "${PREPARER}"
  !insertmacro InstallPlayerTools
  CreateShortCut "$INSTDIR\game\add from downloaded database.lnk" "$INSTDIR\game\add from downloaded database.exe"
  CreateShortCut "$INSTDIR\game\Pulisci ZIP.lnk" "$INSTDIR\game\add from downloaded database.exe" "--clean-zips"
!endif
  !insertmacro InstallPreparedPlayerData
  !insertmacro InstallHistoricalPlayerAdditions
!ifdef PREPARER
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
!if /FileExists "${GAME_DIR}/HistoricalClubs/clubs.tsv"
  File "/oname=gold-historical-clubs.tsv" "${GAME_DIR}/HistoricalClubs/clubs.tsv"
!else
  File "/oname=gold-historical-clubs.tsv" "../historical-rosters-lot6/HistoricalClubs/clubs.tsv"
!endif
  CreateDirectory "$INSTDIR\game\HistoricalClubs"
  ClearErrors
  ExecWait '"$INSTDIR\game\add from downloaded database.exe" --merge-historical-clubs "$PLUGINSDIR\gold-historical-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
  ${If} ${Errors}
  ${OrIf} $0 != 0
    MessageBox MB_OK|MB_ICONSTOP "Historical club registry could not be updated."
    Abort
  ${EndIf}
  File "/oname=gold-oceania-clubs.tsv" "../oceania/clubs.tsv"
  ClearErrors
  ExecWait '"$INSTDIR\game\add from downloaded database.exe" --merge-historical-clubs "$PLUGINSDIR\gold-oceania-clubs.tsv" "$INSTDIR\game\HistoricalClubs\clubs.tsv"' $0
  ${If} ${Errors}
  ${OrIf} $0 != 0
    MessageBox MB_OK|MB_ICONSTOP "Oceania club registry could not be updated."
    Abort
  ${EndIf}
  ExecWait '"$INSTDIR\game\add from downloaded database.exe" --sync-bundled' $0
  ${If} $0 == 0
    !insertmacro CleanHistoricalPlayerAdditions
  ${Else}
    DetailPrint "Ripetere la sincronizzazione dal preparatore prima di creare una partita."
  ${EndIf}
!endif
!ifdef SEASON_ZIP
  SetOutPath "$INSTDIR\game\Seasons"
  File "/oname=3.9.68.zip" "${SEASON_ZIP}"
!endif
!ifdef GOLD_REPAIR_CLUBS
  SetOutPath "$INSTDIR\game"
  File "/oname=catalog-club-aliases.tsv" "../catalog-club-aliases.tsv"
  CreateShortCut "$INSTDIR\game\Repair catalogue clubs.lnk" "$INSTDIR\game\add from downloaded database.exe" "--repair-clubs"
  ExecWait '"$INSTDIR\game\add from downloaded database.exe" --repair-clubs' $0
  ${If} $0 != 0
    MessageBox MB_OK|MB_ICONEXCLAMATION "Club catalogue repair could not finish. Close the game and run Repair catalogue clubs from the game folder."
    SetErrorLevel 7
  ${EndIf}
!endif
!ifdef GOLD_TUSCANY_DB
  SetShellVarContext current
  SetOverwrite off
  SetOutPath "$APPDATA\cm0102\Databases\Toscana 2026-27 (Gold 3.1)"
  File "${GOLD_TUSCANY_DB}\*.dat"
  SetOverwrite on
!endif
  SetOutPath "$INSTDIR"

  WriteUninstaller "$INSTDIR\Uninstall.exe"

  SetShellVarContext all
  Delete "$SMPROGRAMS\CM 01-02 Bosman Edition.lnk"
  Delete "$DESKTOP\CM 01-02 Bosman Edition.lnk"
  ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102BosmanEdition" "InstallLocation"
  ${If} $0 == "$INSTDIR"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\CM0102BosmanEdition"
    DeleteRegKey HKLM "Software\CM0102BosmanEdition"
  ${EndIf}
  Delete "$INSTDIR\${LEGACY_PROGRAM}"
  CreateShortCut "$SMPROGRAMS\${FILE_NAME}.lnk" "$INSTDIR\${PROGRAM}" "" "$INSTDIR\${PROGRAM}" 0
  CreateShortCut "$INSTDIR\Avvia Gold Edition.lnk" "$INSTDIR\${PROGRAM}" "" "$INSTDIR\${PROGRAM}" 0
  CreateShortCut "$DESKTOP\${FILE_NAME}.lnk" "$INSTDIR\${PROGRAM}" "" "$INSTDIR\${PROGRAM}" 0

  WriteRegStr HKLM "${APP_KEY}" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "${PRODUCT}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${DISPLAY_VERSION}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "An unofficial fan project"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\${PROGRAM}"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  SetShellVarContext all
  Delete "$SMPROGRAMS\${FILE_NAME}.lnk"
  Delete "$DESKTOP\${FILE_NAME}.lnk"

  Delete "$INSTDIR\${PROGRAM}"
  Delete "$INSTDIR\Avvia Gold Edition.lnk"
  Delete "$INSTDIR\add from downloaded database.exe"
  Delete "$INSTDIR\add from downloaded database.lnk"
  Delete "$INSTDIR\Pulisci ZIP.lnk"
!ifdef UNINSTALL_FILES
  !include "${UNINSTALL_FILES}"
!else
  ; Legacy builds have no owned-file inventory: preserve the game directory,
  ; which can contain user-chosen saves and source archives.
!endif
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"

  DeleteRegKey HKLM "${UNINSTALL_KEY}"
  DeleteRegKey HKLM "${APP_KEY}"

  ; The saves in $APPDATA\cm0102 stay. The last page says where they are.
  SetShellVarContext current
SectionEnd
