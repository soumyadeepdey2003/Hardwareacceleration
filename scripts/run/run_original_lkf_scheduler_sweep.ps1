param(
    [int]$Warmups = 3,
    [int]$Repetitions = 11,
    [int]$MaxTracks = 256
)

$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Set-Location $Root

Write-Host "`n===== ORIGINAL LKF SCHEDULER SCALING SWEEP =====" -ForegroundColor Cyan

if ($Warmups -lt 0) {
    throw "Warmups cannot be negative."
}

if ($Repetitions -lt 3) {
    throw "Use at least three repetitions."
}

if ($MaxTracks -lt 1) {
    throw "MaxTracks must be positive."
}

$CompilerCommand = Get-Command g++ -ErrorAction Stop
$Compiler = $CompilerCommand.Source

if ([string]::IsNullOrWhiteSpace($Compiler)) {
    $Compiler = $CompilerCommand.Name
}

$BuildDirectory = Join-Path $Root "build\original_lkf"
$ResultsDirectory = Join-Path $Root "benchmarks\results\scheduler_sweep"

New-Item -ItemType Directory -Force -Path $BuildDirectory, $ResultsDirectory |
    Out-Null

$BenchmarkSource = "benchmarks/lkf/original_lkf_scheduler_comparison.cpp"
$Executable = Join-Path $BuildDirectory "original_lkf_scheduler_comparison.exe"

$Sources = @(
    "src/common/operation_dag.cpp",
    "src/common/ready_queue_scheduler.cpp",
    "src/lkf/original/cpu/lkf_original_cpu_sequential.cpp",
    $BenchmarkSource
)

foreach ($Source in $Sources) {
    if (!(Test-Path -LiteralPath (Join-Path $Root $Source) -PathType Leaf)) {
        throw "Required Batch 6 source file missing: $Source"
    }
}

$CompilerArguments = @(
    "-std=c++17",
    "-O2",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-pthread",
    "-Iinclude",
    "-I."
)

$CompilerArguments += $Sources
$CompilerArguments += @("-o", $Executable)

Write-Host "`n[1/3] Compiling the existing Batch 6 benchmark..." -ForegroundColor Yellow

& $Compiler @CompilerArguments

if ($LASTEXITCODE -ne 0) {
    throw "Benchmark compilation failed. No sweep was started."
}

$WorkerConfigurations = @(1, 2, 4, 8, 0)
$AllRows = New-Object 'System.Collections.Generic.List[object]'

Write-Host "`n[2/3] Running worker-count configurations..." -ForegroundColor Yellow
Write-Host "Workers: $($WorkerConfigurations -join ', ')"
Write-Host "Warm-ups: $Warmups"
Write-Host "Repetitions: $Repetitions"
Write-Host "Maximum tracks: $MaxTracks"

foreach ($Workers in $WorkerConfigurations) {
    $WorkerLabel = if ($Workers -eq 0) { "auto" } else { "$Workers" }

    $RawCsv = Join-Path `
        $ResultsDirectory `
        "original_lkf_workers_$WorkerLabel.csv"

    Write-Host "`n--- Workers: $WorkerLabel ---" -ForegroundColor Cyan

    & $Executable `
        --workers $Workers `
        --warmups $Warmups `
        --repetitions $Repetitions `
        --max-tracks $MaxTracks `
        --output $RawCsv

    if ($LASTEXITCODE -ne 0) {
        throw "Benchmark failed for workers=$Workers. Existing raw CSVs are retained."
    }

    if (!(Test-Path -LiteralPath $RawCsv -PathType Leaf)) {
        throw "Expected raw CSV was not created: $RawCsv"
    }

    $WorkerRows = @(Import-Csv -LiteralPath $RawCsv)

    if ($WorkerRows.Count -eq 0) {
        throw "Raw CSV contains no records: $RawCsv"
    }

    foreach ($Row in $WorkerRows) {
        $AllRows.Add($Row)
    }

    Write-Host "[SAVED] $RawCsv" -ForegroundColor Green
}

# ------------------------------------------------------------
# Aggregate raw CSVs
# ------------------------------------------------------------

Write-Host "`n[3/3] Creating aggregate results and report..." -ForegroundColor Yellow

$AggregateCsv = Join-Path `
    $ResultsDirectory `
    "original_lkf_scheduler_sweep_all_workers.csv"

$ReportPath = Join-Path `
    $ResultsDirectory `
    "original_lkf_scheduler_sweep_report.md"

$AllRows |
    Export-Csv -LiteralPath $AggregateCsv -NoTypeInformation -Encoding UTF8

if (!(Test-Path -LiteralPath $AggregateCsv -PathType Leaf)) {
    throw "Aggregate CSV was not created."
}

$AnalyzerPath = Join-Path `
    $Root `
    "scripts\analysis\analyze_original_lkf_scheduler_sweep.ps1"

& powershell.exe `
    -NoProfile `
    -ExecutionPolicy Bypass `
    -File $AnalyzerPath `
    -InputCsv $AggregateCsv `
    -ReportPath $ReportPath

if ($LASTEXITCODE -ne 0) {
    throw "Aggregate analysis failed."
}

Write-Host "`n===== BATCH 7 COMPLETED =====" -ForegroundColor Green
Write-Host "Compiler: $Compiler"
Write-Host "Raw worker CSV files: $($WorkerConfigurations.Count)"
Write-Host "Aggregate records: $($AllRows.Count)"
Write-Host "Aggregate CSV: $AggregateCsv"
Write-Host "Report: $ReportPath"