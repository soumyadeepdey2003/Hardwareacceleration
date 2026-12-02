$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location $Root

$Compiler = Get-Command g++ -ErrorAction Stop

New-Item -ItemType Directory -Force -Path "build" | Out-Null

$Flags = @(
    "-std=c++17",
    "-O2",
    "-pthread",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-I",
    "include"
)

Write-Host "`n===== BATCH 4 VALIDATION =====" -ForegroundColor Cyan

Write-Host "`n[1/3] Compiling stress validation..." -ForegroundColor Yellow

& $Compiler.Source @Flags `
    "src/common/ready_queue_scheduler.cpp" `
    "tests/common/ready_queue_scheduler_stress_test.cpp" `
    "-o" "build/ready_queue_scheduler_stress_test.exe"

if ($LASTEXITCODE -ne 0) {
    throw "Stress-test compilation failed."
}

Write-Host "`n[2/3] Running stress validation..." -ForegroundColor Yellow

& ".\build\ready_queue_scheduler_stress_test.exe"

if ($LASTEXITCODE -ne 0) {
    throw "Stress validation failed."
}

Write-Host "`n[3/3] Auditing existing benchmark..." -ForegroundColor Yellow

& powershell.exe -NoProfile -ExecutionPolicy Bypass `
    -File ".\scripts\diagnostics\audit_ready_queue_benchmark.ps1"

if ($LASTEXITCODE -ne 0) {
    throw "Benchmark audit failed."
}

Write-Host "`n===== BATCH 4 ALL CHECKS PASSED =====" -ForegroundColor Green
