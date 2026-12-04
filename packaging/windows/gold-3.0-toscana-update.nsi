!define GOLD_BASE_VERSION "3.0"
!define GOLD_UPDATE_VERSION "3.0.0.5"
!define REGION_NAME "Toscana 2026-27"
!define REGION_ID "toscana"
!include "gold-2.6-regional-update.nsi"

Section "Database Toscana 2026-27"
 SetShellVarContext current
 SetOutPath "$APPDATA\cm0102\Databases\Toscana 2026-27"
 File "${TOSCANA_DB}\*.dat"
SectionEnd
