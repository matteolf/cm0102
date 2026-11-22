; Use after PROGRAM and MUI2.nsh, before MUI_PAGE_FINISH.
; MUI checks Run by default: do not define MUI_FINISHPAGE_RUN_NOTCHECKED.
!ifndef GOLD_FINISH_INCLUDED
!define GOLD_FINISH_INCLUDED
!define MUI_FINISHPAGE_RUN ""
!define MUI_FINISHPAGE_RUN_FUNCTION GoldStartGame
!define MUI_FINISHPAGE_RUN_TEXT "Avvia Gold Edition"
Function GoldStartGame
 ; Delegate to the logged-in user's Explorer, not the elevated installer.
 Exec '"$WINDIR\explorer.exe" "$INSTDIR\${PROGRAM}"'
FunctionEnd
!endif
