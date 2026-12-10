param([string]$Label = 'current', [string]$Uv = 'D:\Keil_C51\UV4\UV4.exe', [switch]$Rebuild)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$logRoot = Join-Path $env:TEMP 'energy-refactor-build'
New-Item -ItemType Directory -Path $logRoot -Force | Out-Null
foreach ($board in @('F1', 'F4')) {
    $folder = if ($board -eq 'F4') { '2026_Energy_Mechine_Code_C' } else { '2026_Energy_Mechine_Code_F1' }
    $project = (Get-ChildItem -LiteralPath (Join-Path $root "$folder\MDK-ARM") -Filter '*.uvprojx').FullName
    $log = Join-Path $logRoot "$board-$Label.log"
    $action = if ($Rebuild) { '-r' } else { '-b' }
    $process = Start-Process -FilePath $Uv -ArgumentList @($action, ('"' + $project + '"'), '-o', ('"' + $log + '"')) -WindowStyle Hidden -PassThru
    if (-not $process.WaitForExit(180000)) { throw "$board build timed out; process remains running: $($process.Id)" }
    $output = Get-Content -LiteralPath $log
    $summary = $output | Select-String ' - \d+ Error\(s\), \d+ Warning\(s\)\.'
    if (-not $summary -or ($summary | Where-Object { $_ -notmatch ' - 0 Error\(s\),' }) -or $process.ExitCode -gt 1) { throw "Build failed: $log" }
    Write-Host "$board $summary ($log)"
}
