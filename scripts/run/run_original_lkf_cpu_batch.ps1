param(
    [int]$Workers = 4,
    [int]$Warmups = 3,
    [int]$Repetitions = 11,
    [int]$MaxTracks = 10000
)

$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Set-Location $Root

Write-Host "`n===== ORIGINAL LKF CPU BATCH VALIDATION =====" -ForegroundColor Cyan

$CompilerCommand = Get-Command g++ -ErrorAction Stop
$Compiler = $CompilerCommand.Source

if ([string]::IsNullOrWhiteSpace($Compiler)) {
    $Compiler = $CompilerCommand.Name
}

$BuildDirectory = Join-Path $Root "build\original_lkf_cpu_batch"
$ResultsDirectory = Join-Path $Root "benchmarks\results"

New-Item -ItemType Directory -Force -Path $BuildDirectory, $ResultsDirectory |
    Out-Null

$Flags = @(
    "-std=c++17",
    "-O3",
    "-DNDEBUG",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-fopenmp",
    "-Iinclude"
)

$Sources = @(
    "src/lkf/original/cpu/lkf_original_cpu_sequential.cpp",
    "src/lkf/original/cpu/lkf_original_batch_cpu.cpp"
)

$TestExe = Join-Path $BuildDirectory "original_lkf_cpu_batch_test.exe"
$BenchmarkExe = Join-Path $BuildDirectory "original_lkf_cpu_batch_benchmark.exe"

Write-Host "`n[1/4] Compiling correctness tests..." -ForegroundColor Yellow

$TestArgs = @()
$TestArgs += $Flags
$TestArgs += $Sources
$TestArgs += "tests/lkf/original_lkf_batch_cpu_test.cpp"
$TestArgs += "-o"
$TestArgs += $TestExe

& $Compiler @TestArgs

if ($LASTEXITCODE -ne 0) {
    throw "CPU batch test compilation failed."
}

Write-Host "`n[2/4] Running correctness tests..." -ForegroundColor Yellow

& $TestExe

if ($LASTEXITCODE -ne 0) {
    throw "CPU batch correctness tests failed."
}

Write-Host "`n[3/4] Compiling benchmark..." -ForegroundColor Yellow

$BenchmarkArgs = @()
$BenchmarkArgs += $Flags
$BenchmarkArgs += $Sources
$BenchmarkArgs += "benchmarks/lkf/original_lkf_cpu_batch_benchmark.cpp"
$BenchmarkArgs += "-o"
$BenchmarkArgs += $BenchmarkExe

& $Compiler @BenchmarkArgs

if ($LASTEXITCODE -ne 0) {
    throw "CPU batch benchmark compilation failed."
}

Write-Host "`n[4/4] Running benchmark..." -ForegroundColor Yellow

$Csv = "benchmarks/results/original_lkf_cpu_batch.csv"

& $BenchmarkExe `
    --workers $Workers `
    --warmups $Warmups `
    --repetitions $Repetitions `
    --max-tracks $MaxTracks `
    --csv $Csv

if ($LASTEXITCODE -ne 0) {
    throw "CPU batch benchmark failed."
}

if (!(Test-Path -LiteralPath $Csv -PathType Leaf)) {
    throw "Benchmark CSV was not created."
}

$Rows = @(Import-Csv -LiteralPath $Csv)

if ($Rows.Count -lt 2) {
    throw "Benchmark CSV does not contain the expected result rows."
}

$Groups = @($Rows | Group-Object tracks)

foreach ($Group in $Groups) {
    $Paths = @($Group.Group | ForEach-Object { $_.path } | Sort-Object -Unique)

    if ($Paths.Count -ne 2 -or
        $Paths -notcontains "sequential" -or
        $Paths -notcontains "openmp_static") {
        throw "Incomplete benchmark pair for workload $($Group.Name)."
    }
}

Write-Host "`n===== BATCH 8 PASSED =====" -ForegroundColor Green
Write-Host "Compiler: $Compiler"
Write-Host "OpenMP: compiled with -fopenmp"
Write-Host "Workers requested: $Workers"
Write-Host "Warm-ups: $Warmups"
Write-Host "Repetitions: $Repetitions"
Write-Host "Maximum tracks: $MaxTracks"
Write-Host "CSV rows: $($Rows.Count)"
Write-Host "CSV: $Csv"