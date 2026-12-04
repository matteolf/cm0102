!define GOLD_BASE_VERSION "3.0"
!define GOLD_UPDATE_VERSION "3.0.0.3"
!define REGION_NAME "Pistoia 2026-27"
!define REGION_ID "pistoia"
!include "gold-2.6-regional-update.nsi"

Section "Database Pistoia 2026-27"
 SetShellVarContext current
 SetOutPath "$APPDATA\cm0102\Databases\Pistoia 2026-27"
 File "${PISTOIA_DB}\*.dat"
SectionEnd
