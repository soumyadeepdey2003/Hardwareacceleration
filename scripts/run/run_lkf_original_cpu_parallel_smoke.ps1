$ErrorActionPreference = 'Stop'

$Root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\')).Path
Set-Location $Root

$Compiler = Get-Command g++.exe -ErrorAction Stop

$Sources = @(
    'src/lkf/original/cpu/lkf_original_cpu_sequential.cpp',
    'src/lkf/original/cpu/lkf_original_cpu_parallel.cpp',
    'tests/lkf/original/lkf_original_cpu_parallel_smoke.cpp'
)

foreach ($File in $Sources) {
    if (!(Test-Path -LiteralPath $File)) {
        throw "Missing source: $File"
    }

    if ((Get-Item -LiteralPath $File).Length -eq 0) {
        throw "Empty source: $File"
    }
}

New-Item -ItemType Directory -Force -Path 'build' | Out-Null

$Executable = Join-Path $Root 'build\lkf_original_cpu_parallel_smoke.exe'

Write-Host '[1/2] Compiling sequential reference and parallel implementation'

& $Compiler.Source -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread -I include @Sources -o $Executable

if ($LASTEXITCODE -ne 0) {
    throw 'Generation 3 compilation failed.'
}

Write-Host '[2/2] Running parallel mathematical tests'

& $Executable

if ($LASTEXITCODE -ne 0) {
    throw 'Generation 3 parallel tests failed.'
}

Write-Host 'GENERATION 3 PARALLEL TESTS PASSED' -ForegroundColor Green