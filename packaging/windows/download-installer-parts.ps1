param(
    [Parameter(Mandatory = $true)][string]$BaseUrl,
    [Parameter(Mandatory = $true)][string]$Directory,
    [Parameter(Mandatory = $true)][string]$Prefix,
    [Parameter(Mandatory = $true)][int]$Count
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
try {
    for ($i = 1; $i -le $Count; $i++) {
        $name = '{0}.{1:D3}' -f $Prefix, $i
        Write-Host ("Gold Edition - download {0}/{1}" -f $i, $Count)
        $target = Join-Path $Directory $name
        for ($attempt = 1; ; $attempt++) {
            try {
                Invoke-WebRequest -UseBasicParsing -Uri "$BaseUrl/$name" -OutFile $target -TimeoutSec 120
                break
            } catch {
                Remove-Item -LiteralPath $target -ErrorAction SilentlyContinue
                if ($attempt -ge 3) { throw }
                Start-Sleep -Seconds $attempt
            }
        }
    }
} catch {
    Write-Error $_
    exit 1
}
