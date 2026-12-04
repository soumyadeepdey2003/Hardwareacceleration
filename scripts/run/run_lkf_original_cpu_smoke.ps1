$ErrorActionPreference = 'Stop'

$Root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\')).Path
Set-Location $Root

$Compiler = Get-Command g++.exe -ErrorAction SilentlyContinue

if (!$Compiler) {
    throw 'g++.exe not found. Configure MinGW GCC before running this script.'
}

$Sources = @(
    'src/lkf/original/cpu/lkf_original_cpu_sequential.cpp',
    'tests/lkf/original/lkf_original_cpu_smoke.cpp'
)

foreach ($File in $Sources) {
    if (!(Test-Path $File) -or (Get-Item $File).Length -eq 0) {
        throw "Missing or empty source: $File"
    }
}

New-Item -ItemType Directory -Force -Path 'build' | Out-Null

$Executable = 'build/lkf_original_cpu_smoke.exe'

Write-Host '[1/2] Compiling original LKF CPU stages'

& $Compiler.Source -std=c++17 -O2 -Wall -Wextra -Wpedantic -I include @Sources -o $Executable

if ($LASTEXITCODE -ne 0) {
    throw 'Compilation failed.'
}

Write-Host '[2/2] Running mathematical smoke tests'

& $Executable

if ($LASTEXITCODE -ne 0) {
    throw 'Original LKF CPU smoke tests failed.'
}

Write-Host 'GENERATION 2 SMOKE TESTS PASSED' -ForegroundColor Green