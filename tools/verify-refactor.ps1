param([switch]$SkipFirmware, [string]$Uv = 'D:\Keil_C51\UV4\UV4.exe')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
Push-Location $root
try {
    foreach ($test in @('test_refactor.py', 'test_communication.py', 'test_initialization.py', 'test_motor.py')) {
        python (Join-Path $PSScriptRoot $test)
        if ($LASTEXITCODE -ne 0) { throw "$test failed" }
    }
    $exe = Join-Path $env:TEMP ('energy-protocol-' + [guid]::NewGuid().ToString('N') + '.exe')
    try {
        gcc -std=c99 -Wall -Wextra -Werror tests/protocol_test.c -o $exe
        if ($LASTEXITCODE -ne 0) { throw 'Protocol test compilation failed' }
        & $exe
        if ($LASTEXITCODE -ne 0) { throw 'Protocol test failed' }
    }
    finally { if (Test-Path -LiteralPath $exe) { Remove-Item -LiteralPath $exe } }
    $formatter = (Get-Command clang-format -ErrorAction SilentlyContinue).Source
    if (-not $formatter) {
        $formatter = Get-ChildItem "$env:USERPROFILE\.vscode\extensions\ms-vscode.cpptools-*\LLVM\bin\clang-format.exe" |
            Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName
    }
    if (-not $formatter) { throw 'clang-format not found' }
    $files = Get-ChildItem Common, tests, 2026_Energy_Mechine_Code_F1/Application, 2026_Energy_Mechine_Code_F4/Application -Recurse -File |
        Where-Object { $_.Extension -in '.c', '.h' }
    foreach ($file in $files) {
        & $formatter --style=file --dry-run --Werror --ferror-limit=1 $file.FullName
        if ($LASTEXITCODE -ne 0) { throw "Format check failed: $($file.FullName)" }
    }
    if (-not $SkipFirmware) {
        & "$PSScriptRoot\build_firmware.ps1" -Label verified -Uv $Uv -Rebuild
    }
    Write-Host 'All requested automated checks passed. Hardware verification is separate.'
}
finally { Pop-Location }
