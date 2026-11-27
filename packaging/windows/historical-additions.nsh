; Default cumulative historical data; an older lot can pin its own inputs.
!ifndef GOLD_HISTORICAL_DATA
 !define GOLD_HISTORICAL_DATA "../historical-club-rosters-lot3"
!endif
!ifndef GOLD_HISTORICAL_GENERATION
 !define GOLD_HISTORICAL_GENERATION "c8c99df931159729"
!endif
!ifndef GOLD_HISTORICAL_PREVIOUS
 !define GOLD_HISTORICAL_PREVIOUS "7c28fa0bd59d3e49"
!endif
!macro InstallHistoricalPlayerAdditions
 SetOutPath "$INSTDIR\game\EarlyFootballImports"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/catalog-${GOLD_HISTORICAL_PREVIOUS}.dat"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/players-${GOLD_HISTORICAL_PREVIOUS}.bin"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/catalog-${GOLD_HISTORICAL_GENERATION}.dat"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/players-${GOLD_HISTORICAL_GENERATION}.bin"
 File "${__FILEDIR__}/${GOLD_HISTORICAL_DATA}/EarlyFootballImports/current"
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
