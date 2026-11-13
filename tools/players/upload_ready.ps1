# Invoked by the preparer; Windows PowerShell 5.1 compatible.
param(
    [Parameter(Mandatory=$true)][string]$Repository,
    [string]$SourceRoot = "",
    [string]$WorkRoot = "",
    [switch]$AllowLocalRemote
)
$ErrorActionPreference = "Stop"
$git = $null
$allowed = '^packaging/player-data-upload/(manifest\.json|players-data\.zip\.part-\d+)$'
function Git-Read([string[]]$Arguments) {
    $value = @(& $git @Arguments)
    if ($LASTEXITCODE -ne 0) { throw "Git non riuscito: $($Arguments[0])." }
    return ($value -join "`n").Trim()
}
function Git-Run([string[]]$Arguments) {
    & $git @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Git non riuscito: $($Arguments[0]). Invio interrotto." }
}
function Assert-DataOnly([string]$Paths) {
    foreach ($path in ($Paths -split "`n")) {
        if ($path -and $path -notmatch $allowed) { throw "File estraneo ai dati: $path. Nessun push." }
    }
}
$job = $null
$success = $false
try {
    $git = (Get-Command git -ErrorAction Stop).Source
    $repo = Git-Read -Arguments @('-C', $Repository, 'rev-parse', '--show-toplevel')
    $remote = Git-Read -Arguments @('-C', $repo, 'remote', 'get-url', 'origin')
    if (!$AllowLocalRemote -and $remote -notmatch '^(https://github\.com/|git@github\.com:)[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+(?:\.git)?$') {
        throw "Origin deve essere una repo GitHub HTTPS o SSH, senza credenziali nell'URL."
    }
    $author = @(& $git -C $repo config --get user.name)
    if ($LASTEXITCODE -ne 0 -or !$author) { throw "Manca user.name nella configurazione Git." }
    $email = @(& $git -C $repo config --get user.email)
    if ($LASTEXITCODE -ne 0 -or !$email) { throw "Manca user.email nella configurazione Git." }
    if (!$SourceRoot) { $SourceRoot = Join-Path $env:APPDATA 'cm0102' }
    if (!$WorkRoot) { $WorkRoot = Join-Path $SourceRoot 'RepoUploads' }
    New-Item -ItemType Directory -Force -Path $WorkRoot | Out-Null
    $job = Join-Path $WorkRoot ([Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $job | Out-Null
    $clone = Join-Path $job 'repository'
    Write-Host "1/5 Destinazione: $remote - ramo main"
    Write-Host "Il clone originale e le sue modifiche locali restano intatti."
    # No checkout: do not download old installers/parts or execute repository files.
    Git-Run -Arguments @('clone', '--quiet', '--no-checkout', '--depth', '1', '--filter=blob:none', '--single-branch', '--branch', 'main', '--', $remote, $clone)
    Git-Run -Arguments @('-C', $clone, 'reset', '--mixed', '--quiet', 'HEAD')
    $base = Git-Read -Arguments @('-C', $clone, 'rev-parse', 'HEAD')
    Git-Run -Arguments @('-C', $clone, 'config', 'user.name', ($author -join ''))
    Git-Run -Arguments @('-C', $clone, 'config', 'user.email', ($email -join ''))
    Write-Host "2/5 Esportazione della generazione corrente e suddivisione in parti da 20 MB."
    $payload = Join-Path $job 'player-data'
    $upload = Join-Path $clone 'packaging/player-data-upload'
    $exporter = Join-Path $PSScriptRoot 'export_ready.ps1'
    & $exporter -Destination $payload -RepositoryParts -UploadDestination $upload -SourceRoot $SourceRoot
    $manifest = Get-Content -LiteralPath (Join-Path $upload 'manifest.json') -Raw | ConvertFrom-Json
    if (!$manifest.parts -or $manifest.generation -notmatch '^[0-9a-f]{16}$') { throw 'Pacchetto esportato non valido.' }
    Write-Host "3/5 Generazione $($manifest.generation): $(@($manifest.parts).Count) parti. Preparazione commit dati."
    # Drop only known old data paths from this temporary index. Other HEAD files
    # stay in the index even though --no-checkout does not materialize them.
    $old = Git-Read -Arguments @('-C', $clone, 'ls-files', '--', 'packaging/player-data-upload/')
    foreach ($path in ($old -split "`n")) {
        if ($path -match $allowed) { Git-Run -Arguments @('-C', $clone, 'rm', '--quiet', '--cached', '--ignore-unmatch', '--', $path) }
    }
    Git-Run -Arguments @('-C', $clone, 'add', '--', 'packaging/player-data-upload/manifest.json')
    foreach ($part in @($manifest.parts)) {
        if ($part.name -notmatch '^players-data\.zip\.part-\d+$') { throw 'Nome parte non valido.' }
        Git-Run -Arguments @('-C', $clone, 'add', '--', ('packaging/player-data-upload/' + $part.name))
    }
    Assert-DataOnly (Git-Read -Arguments @('-C', $clone, 'diff', '--cached', '--name-only', '--no-renames'))
    & $git -C $clone diff --cached --quiet --no-renames
    $difference = $LASTEXITCODE
    if ($difference -eq 0) {
        Write-Host 'COMPLETATO: questi dati sono gia presenti nella repo. Nessun nuovo commit.'
        $success = $true
    } else {
        if ($difference -ne 1) { throw 'Impossibile controllare il commit preparato.' }
        Write-Host '4/5 Commit dei soli dati elaborati.'
        Git-Run -Arguments @('-C', $clone, '-c', 'diff.renames=false', 'commit', '--quiet', '-m', ('Aggiorna dati giocatori elaborati ' + $manifest.generation))
        Assert-DataOnly (Git-Read -Arguments @('-C', $clone, 'diff', '--name-only', '--no-renames', $base, 'HEAD'))
        Write-Host '5/5 Invio a origin/main. Git puo richiedere accesso tramite il gestore credenziali.'
        Git-Run -Arguments @('-C', $clone, 'push', 'origin', 'HEAD:refs/heads/main')
        $commit = Git-Read -Arguments @('-C', $clone, 'rev-parse', 'HEAD')
        Write-Host "COMPLETATO: dati inviati alla repo. Commit $commit"
        $success = $true
    }
} catch {
    Write-Host "INVIO NON COMPLETATO: $($_.Exception.Message)" -ForegroundColor Red
    if ($job) { Write-Host "Copia di lavoro conservata in: $job" }
    Write-Host 'Correggi il problema segnalato e ripeti Invia alla repo. Il clone originale non e stato modificato.'
    exit 1
} finally {
    if ($success -and $job) { Remove-Item -LiteralPath $job -Recurse -Force }
}
