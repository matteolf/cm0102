; Default cumulative historical data; an older lot can pin its own inputs.
!ifndef GOLD_HISTORICAL_DATA
 !define GOLD_HISTORICAL_DATA "../historical-catalog"
 !define GOLD_HISTORICAL_DEFAULT_CATALOG
 !define GOLD_HISTORICAL_PREVIOUS_DATA "../historical-catalog"
!endif
!ifndef GOLD_HISTORICAL_PREVIOUS_DATA
 !define GOLD_HISTORICAL_PREVIOUS_DATA "${GOLD_HISTORICAL_DATA}"
!endif
!ifndef GOLD_HISTORICAL_GENERATION
 !define GOLD_HISTORICAL_GENERATION "b805fb633f57908a"
!endif
!ifndef GOLD_HISTORICAL_PREVIOUS
 !define GOLD_HISTORICAL_PREVIOUS "75e3a8e21a484d16"
!endif
!macro InstallHistoricalPlayerAdditions
 SetOutPath "$INSTDIR\game\EarlyFootballImports"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_PREVIOUS_DATA}/EarlyFootballImports/catalog-${GOLD_HISTORICAL_PREVIOUS}.dat"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_PREVIOUS_DATA}/EarlyFootballImports/players-${GOLD_HISTORICAL_PREVIOUS}.bin"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/catalog-${GOLD_HISTORICAL_GENERATION}.dat"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/players-${GOLD_HISTORICAL_GENERATION}.bin"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/current"
 !ifdef GOLD_HISTORICAL_DEFAULT_CATALOG
  File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/factory-previous"
 !endif
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/manifest.json"
!macroend
!macro CleanHistoricalPlayerAdditions
 Delete "$INSTDIR\game\EarlyFootballImports\catalog-${GOLD_HISTORICAL_PREVIOUS}.dat"
 Delete "$INSTDIR\game\EarlyFootballImports\players-${GOLD_HISTORICAL_PREVIOUS}.bin"
 !if "${GOLD_HISTORICAL_GENERATION}" != "1c504f6ddf0bd6df"
 !if "${GOLD_HISTORICAL_PREVIOUS}" != "1c504f6ddf0bd6df"
  Delete "$INSTDIR\game\EarlyFootballImports\catalog-1c504f6ddf0bd6df.dat"
  Delete "$INSTDIR\game\EarlyFootballImports\players-1c504f6ddf0bd6df.bin"
 !endif
 !endif
 !if "${GOLD_HISTORICAL_GENERATION}" != "c388b4bfea2c012a"
 !if "${GOLD_HISTORICAL_PREVIOUS}" != "c388b4bfea2c012a"
  Delete "$INSTDIR\game\EarlyFootballImports\catalog-c388b4bfea2c012a.dat"
  Delete "$INSTDIR\game\EarlyFootballImports\players-c388b4bfea2c012a.bin"
 !endif
 !endif
!macroend
