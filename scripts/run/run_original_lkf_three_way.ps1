param(
    [int]$Workers = 4,
    [int]$Warmups = 2,
    [int]$Repetitions = 9,
    [int]$MaxTracks = 128
)

$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Set-Location $Root

Write-Host "`n===== ORIGINAL LKF THREE-WAY COMPARISON =====" -ForegroundColor Cyan

$CompilerCommand = Get-Command g++ -ErrorAction Stop
$Compiler = $CompilerCommand.Source

if ([string]::IsNullOrWhiteSpace($Compiler)) {
    $Compiler = $CompilerCommand.Name
}

$BuildDirectory = Join-Path $Root "build\original_lkf"
$ResultsDirectory = Join-Path $Root "benchmarks\results"

New-Item -ItemType Directory -Force -Path $BuildDirectory, $ResultsDirectory |
    Out-Null

$CommonFlags = @(
    "-std=c++17",
    "-O2",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-pthread",
    "-Iinclude",
    "-I."
)

$CommonSources = @(
    "src/common/operation_dag.cpp",
    "src/common/ready_queue_scheduler.cpp",
    "src/lkf/original/cpu/lkf_original_cpu_sequential.cpp"
)

$TestExe = Join-Path $BuildDirectory "original_lkf_scheduler_comparison_test.exe"
$BenchmarkExe = Join-Path $BuildDirectory "original_lkf_scheduler_comparison.exe"

Write-Host "`n[1/4] Compiling numerical equivalence test..." -ForegroundColor Yellow

$TestArguments = @()
$TestArguments += $CommonFlags
$TestArguments += $CommonSources
$TestArguments += "tests/lkf/original_lkf_scheduler_comparison_test.cpp"
$TestArguments += "-o"
$TestArguments += $TestExe

& $Compiler @TestArguments

if ($LASTEXITCODE -ne 0) {
    throw "Three-way numerical test compilation failed."
}

Write-Host "`n[2/4] Running numerical equivalence test..." -ForegroundColor Yellow

& $TestExe

if ($LASTEXITCODE -ne 0) {
    throw "Three-way numerical equivalence test failed. Benchmark stopped."
}

Write-Host "`n[3/4] Compiling benchmark..." -ForegroundColor Yellow

$BenchmarkArguments = @()
$BenchmarkArguments += $CommonFlags
$BenchmarkArguments += $CommonSources
$BenchmarkArguments += "benchmarks/lkf/original_lkf_scheduler_comparison.cpp"
$BenchmarkArguments += "-o"
$BenchmarkArguments += $BenchmarkExe

& $Compiler @BenchmarkArguments

if ($LASTEXITCODE -ne 0) {
    throw "Three-way benchmark compilation failed."
}

Write-Host "`n[4/4] Running benchmark..." -ForegroundColor Yellow

$Csv = "benchmarks/results/original_lkf_three_way_scheduler.csv"

& $BenchmarkExe `
    --workers $Workers `
    --warmups $Warmups `
    --repetitions $Repetitions `
    --max-tracks $MaxTracks `
    --output $Csv

if ($LASTEXITCODE -ne 0) {
    throw "Three-way benchmark failed."
}

if (!(Test-Path -LiteralPath $Csv -PathType Leaf)) {
    throw "Benchmark CSV was not created."
}

$Rows = @(Import-Csv -LiteralPath $Csv)

if ($Rows.Count -eq 0) {
    throw "Benchmark CSV contains no data rows."
}

Write-Host "`n===== BATCH 6 VALIDATION PASSED =====" -ForegroundColor Green
Write-Host "Compiler: $Compiler"
Write-Host "Workers: $Workers"
Write-Host "Warm-ups: $Warmups"
Write-Host "Repetitions: $Repetitions"
Write-Host "CSV records: $($Rows.Count)"
Write-Host "CSV: $Csv"