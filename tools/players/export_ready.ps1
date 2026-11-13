param(
    [string]$Destination = (Join-Path $PSScriptRoot "../../packaging/player-data"),
    [switch]$RepositoryParts,
    [string]$UploadDestination = (Join-Path $PSScriptRoot "../../packaging/player-data-upload")
)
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
    if (!(Test-Path -LiteralPath $path)) { throw "Manca $name. Esegui prima Compatta pacchetto giocatori nel preparatore." }
    Copy-Item -LiteralPath $path -Destination $target -Force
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
if ((Get-Content -LiteralPath (Join-Path $imports "current") -Raw).Trim() -ne $token) {
    throw "I dati sono cambiati durante l'esportazione. Chiudi gioco e preparatore e riprova."
}
if ($RepositoryParts) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $stage = Join-Path ([System.IO.Path]::GetTempPath()) ([System.Guid]::NewGuid().ToString())
    New-Item -ItemType Directory -Path $stage | Out-Null
    $archive = Join-Path $stage "players-data.zip"
    try {
        # Package only known runtime files, never old CSVs, ZIPs or saves.
        $payload = Join-Path $stage "payload"
        $payloadImports = Join-Path $payload "PlayerImports"
        $payloadNames = Join-Path $payload "PreparedDatabases"
        New-Item -ItemType Directory -Path $payloadImports, $payloadNames | Out-Null
        foreach ($name in @("current", "catalog-$token.dat", "players-$token.bin", "new-players.bin", "base-updates.bin")) {
            Copy-Item -LiteralPath (Join-Path $target $name) -Destination $payloadImports
        }
        Get-ChildItem -LiteralPath $names -Filter "names-v1-*.bin" -File | Copy-Item -Destination $payloadNames
        [System.IO.Compression.ZipFile]::CreateFromDirectory($payload, $archive, [System.IO.Compression.CompressionLevel]::Optimal, $false)
        New-Item -ItemType Directory -Force -Path $UploadDestination | Out-Null
        $parts = @()
        $inputStream = [System.IO.File]::OpenRead($archive)
        try {
            $buffer = New-Object byte[] (20MB)
            $index = 1
            while ($inputStream.Position -lt $inputStream.Length) {
                $count = 0
                while ($count -lt $buffer.Length) {
                    $read = $inputStream.Read($buffer, $count, $buffer.Length - $count)
                    if (!$read) { break }
                    $count += $read
                }
                $name = "players-data.zip.part-{0:D4}" -f $index
                $path = Join-Path $UploadDestination $name
                $outputStream = [System.IO.File]::Create("$path.tmp")
                try { $outputStream.Write($buffer, 0, $count) } finally { $outputStream.Dispose() }
                Move-Item -LiteralPath "$path.tmp" -Destination $path -Force
                $parts += @{ name = $name; bytes = $count }
                $index++
            }
        } finally { $inputStream.Dispose() }
        $manifest = @{ version = 1; generation = $token; sha256 = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLower(); parts = $parts }
        $json = $manifest | ConvertTo-Json -Depth 5
        [System.IO.File]::WriteAllText((Join-Path $UploadDestination "manifest.json.tmp"), $json, [System.Text.UTF8Encoding]::new($false))
        Move-Item -LiteralPath (Join-Path $UploadDestination "manifest.json.tmp") -Destination (Join-Path $UploadDestination "manifest.json") -Force
        $keep = @($parts | ForEach-Object { $_.name })
        Get-ChildItem -LiteralPath $UploadDestination -Filter "players-data.zip.part-*" -File | Where-Object { $_.Name -notin $keep } | Remove-Item -Force
        Write-Host "CARICA nella repo packaging/player-data-upload TUTTI i file di: $UploadDestination"
    } finally { Remove-Item -LiteralPath $stage -Recurse -Force }
}
