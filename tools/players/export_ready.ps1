param([string]$Destination = (Join-Path $PSScriptRoot "../../packaging/player-data"))
$ErrorActionPreference = "Stop"
$source = Join-Path $env:APPDATA "cm0102"
$imports = Join-Path $source "PlayerImports"
$token = (Get-Content -LiteralPath (Join-Path $imports "current") -Raw).Trim()
if ($token -notmatch '^[0-9a-f]{16}$') { throw "Generazione non valida. Esegui prima add from downloaded database.exe." }
$target = Join-Path $Destination "PlayerImports"
$names = Join-Path $Destination "PreparedDatabases"
New-Item -ItemType Directory -Force -Path $target, $names | Out-Null
foreach ($name in @("catalog-$token.dat", "players-$token.bin")) {
    Copy-Item -LiteralPath (Join-Path $imports $name) -Destination $target -Force
}
foreach ($name in @("new-players.bin", "base-updates.bin")) {
    $path = Join-Path $imports $name
    if (Test-Path -LiteralPath $path) { Copy-Item -LiteralPath $path -Destination $target -Force }
}
$prepared = Join-Path $source "PreparedDatabases"
if (Test-Path -LiteralPath $prepared) {
    Get-ChildItem -LiteralPath $prepared -Filter "names-v1-*.bin" -File | Copy-Item -Destination $names -Force
}
# Publish the generation selector after both immutable generation files.
[System.IO.File]::WriteAllText((Join-Path $target "current.tmp"), "$token`n", [System.Text.Encoding]::ASCII)
Move-Item -LiteralPath (Join-Path $target "current.tmp") -Destination (Join-Path $target "current") -Force
# Remove obsolete generation pairs only after publishing the new selector.
Get-ChildItem -LiteralPath $target -File | Where-Object {
    $_.Name -match '^(catalog-[0-9a-f]{16}\.dat|players-[0-9a-f]{16}\.bin)$' -and
    $_.Name -ne "catalog-$token.dat" -and $_.Name -ne "players-$token.bin"
} | Remove-Item -Force
Write-Host "Dati elaborati esportati in $Destination"
