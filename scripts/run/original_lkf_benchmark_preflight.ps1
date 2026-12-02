$ErrorActionPreference = "Stop"

$Root = (Get-Location).Path

Set-Location $Root

Write-Host "`n===== ORIGINAL LKF BENCHMARK PREFLIGHT =====" -ForegroundColor Cyan

$Required = @(
    "include\lkf\lkf_types.hpp",
    "include\lkf\lkf_original.hpp",
    "src\lkf\original\cpu\lkf_original_cpu_sequential.cpp",
    "src\lkf\original\cpu\lkf_original_cpu_parallel.cpp",
    "tests\lkf\reference\lkf_original_reference.hpp",
    "tests\lkf\reference\lkf_original_reference.cpp",
    "tests\lkf\original_lkf_reference_validation.cpp",
    "scripts\run\run_original_lkf_full_validation.ps1"
)

$Missing = @()

foreach ($File in $Required) {
    if (Test-Path -LiteralPath (Join-Path $Root $File)) {
        Write-Host "[OK] $File" -ForegroundColor Green
    }
    else {
        Write-Host "[MISSING] $File" -ForegroundColor Red
        $Missing += $File
    }
}

$Compiler = "C:\MinGW\bin\g++.exe"

if (!(Test-Path $Compiler)) {
    $Command = Get-Command g++ -ErrorAction SilentlyContinue

    if ($Command) {
        $Compiler = $Command.Source
    }
    else {
        $Compiler = $null
    }
}

if ($Compiler) {
    Write-Host "`nCompiler: $Compiler" -ForegroundColor Green
    & $Compiler --version | Select-Object -First 1
}
else {
    Write-Host "[WARNING] g++ compiler unavailable." -ForegroundColor Yellow
}

$Nvcc = Get-Command nvcc -ErrorAction SilentlyContinue

if ($Nvcc) {
    Write-Host "CUDA compiler: $($Nvcc.Source)" -ForegroundColor Green
}
else {
    Write-Host "CUDA compiler not found in PATH." -ForegroundColor Yellow
}

if ($Missing.Count -gt 0) {
    throw "Preflight failed: $($Missing.Count) required files missing."
}

if (!$Compiler) {
    throw "Preflight failed: no C++ compiler found."
}

Write-Host "`nPREFLIGHT PASSED." -ForegroundColor Green
Write-Host "No source code was modified."
Write-Host "No benchmark was executed."