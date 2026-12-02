$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location $Root

Write-Host "`n===== READY-QUEUE BUILD AND VALIDATION =====" -ForegroundColor Cyan

$Compiler = Get-Command g++ -ErrorAction SilentlyContinue

if (-not $Compiler) {
    throw "g++ was not found."
}

New-Item -ItemType Directory -Force -Path "build" | Out-Null
New-Item -ItemType Directory -Force -Path "benchmarks\results\raw" | Out-Null

$CommonFlags = @(
    "-std=c++17",
    "-O2",
    "-pthread",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-I",
    "include"
)

Write-Host "`n[1/4] Compiling correctness tests..." -ForegroundColor Yellow

& $Compiler.Source @CommonFlags `
    "src/common/ready_queue_scheduler.cpp" `
    "tests/common/ready_queue_scheduler_test.cpp" `
    "-o" "build/ready_queue_scheduler_test.exe"

if ($LASTEXITCODE -ne 0) {
    throw "Test compilation failed."
}

Write-Host "`n[2/4] Running correctness tests..." -ForegroundColor Yellow

& ".\build\ready_queue_scheduler_test.exe"

if ($LASTEXITCODE -ne 0) {
    throw "Ready-queue correctness tests failed."
}

Write-Host "`n[3/4] Compiling benchmark..." -ForegroundColor Yellow

& $Compiler.Source @CommonFlags `
    "src/common/ready_queue_scheduler.cpp" `
    "benchmarks/common/ready_queue_scheduler_benchmark.cpp" `
    "-o" "build/ready_queue_scheduler_benchmark.exe"

if ($LASTEXITCODE -ne 0) {
    throw "Benchmark compilation failed."
}

Write-Host "`n[4/4] Running benchmark..." -ForegroundColor Yellow

& ".\build\ready_queue_scheduler_benchmark.exe" `
    "benchmarks/results/raw/ready_queue_scheduler.csv"

if ($LASTEXITCODE -ne 0) {
    throw "Benchmark execution failed."
}

Write-Host "`n===== BATCH 3 COMPLETED =====" -ForegroundColor Green
Write-Host "Test executable: build\ready_queue_scheduler_test.exe"
Write-Host "Benchmark executable: build\ready_queue_scheduler_benchmark.exe"
Write-Host "CSV: benchmarks\results\raw\ready_queue_scheduler.csv"
