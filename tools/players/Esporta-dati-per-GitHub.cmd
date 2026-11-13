@echo off
setlocal
set "GOLD_EXPORT_SCRIPT=%~dp0export_ready.ps1"
echo Prima di procedere chiudi il gioco e il preparatore.
echo I dati esportati saranno sul Desktop in player-data-upload.
powershell -NoProfile -ExecutionPolicy Bypass -Command "& $env:GOLD_EXPORT_SCRIPT -Destination (Join-Path ([Environment]::GetFolderPath('Desktop')) 'player-data') -RepositoryParts -UploadDestination (Join-Path ([Environment]::GetFolderPath('Desktop')) 'player-data-upload')"
if errorlevel 1 (
 echo ESPORTAZIONE NON RIUSCITA. Non caricare un pacchetto incompleto.
) else (
 echo Carica TUTTO il contenuto di player-data-upload nella repo: packaging/player-data-upload
)
pause
endlocal
