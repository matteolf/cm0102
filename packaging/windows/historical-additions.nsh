; Current cumulative historical additions. Do not replace user PlayerImports.
!define GOLD_HISTORICAL_GENERATION "c388b4bfea2c012a"
!define GOLD_HISTORICAL_PREVIOUS "1c504f6ddf0bd6df"
!macro InstallHistoricalPlayerAdditions
 SetOutPath "$INSTDIR\game\EarlyFootballImports"
 File "${__FILEDIR__}/../missing-players-1900-1999/EarlyFootballImports/catalog-1c504f6ddf0bd6df.dat"
 File "${__FILEDIR__}/../missing-players-1900-1999/EarlyFootballImports/players-1c504f6ddf0bd6df.bin"
 File "${__FILEDIR__}/../missing-players-1900-1999/EarlyFootballImports/catalog-c388b4bfea2c012a.dat"
 File "${__FILEDIR__}/../missing-players-1900-1999/EarlyFootballImports/players-c388b4bfea2c012a.bin"
 File "${__FILEDIR__}/../missing-players-1900-1999/EarlyFootballImports/current"
 File "${__FILEDIR__}/../missing-players-1900-1999/manifest.json"
!macroend
