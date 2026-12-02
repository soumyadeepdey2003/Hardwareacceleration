param(
    [string]$InputCsv = "benchmarks/results/raw/ready_queue_scheduler.csv"
)

$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location $Root

$InputCsv = [System.IO.Path]::GetFullPath($InputCsv)

if (!(Test-Path -LiteralPath $InputCsv)) {
    throw "Benchmark CSV does not exist: $InputCsv"
}

$Rows = @(Import-Csv -LiteralPath $InputCsv)

if ($Rows.Count -eq 0) {
    throw "Benchmark CSV contains no data."
}

$RequiredColumns = @(
    "tasks",
    "width",
    "depth",
    "work_per_task",
    "threads",
    "sequential_median_ms",
    "ready_queue_median_ms",
    "speedup",
    "completed_tasks",
    "checksum"
)

foreach ($Column in $RequiredColumns) {
    if ($Rows[0].PSObject.Properties.Name -notcontains $Column) {
        throw "Missing benchmark column: $Column"
    }
}

$Culture = [System.Globalization.CultureInfo]::InvariantCulture
$Issues = @()
$ChecksumByConfiguration = @{}
$AuditedRows = @()

foreach ($Row in $Rows) {

    $Tasks = [int]$Row.tasks
    $Completed = [int]$Row.completed_tasks

    $Sequential = [double]::Parse(
        $Row.sequential_median_ms, $Culture
    )

    $Parallel = [double]::Parse(
        $Row.ready_queue_median_ms, $Culture
    )

    $ReportedSpeedup = [double]::Parse(
        $Row.speedup, $Culture
    )

    if ($Tasks -ne $Completed) {
        $Issues += "Incomplete execution: $($Row.tasks) tasks."
    }

    if ($Sequential -le 0 -or $Parallel -le 0) {
        $Issues += "Invalid timing measurement."
        continue
    }

    $RecomputedSpeedup = $Sequential / $Parallel

    $Tolerance = [Math]::Max(
        0.00001,
        [Math]::Abs($RecomputedSpeedup) * 0.00001
    )

    if ([Math]::Abs(
        $ReportedSpeedup - $RecomputedSpeedup
    ) -gt $Tolerance) {
        $Issues += "Speedup calculation mismatch."
    }

    $Key = "$($Row.tasks)|$($Row.width)|$($Row.depth)|$($Row.work_per_task)"

    if ($ChecksumByConfiguration.ContainsKey($Key)) {
        if ($ChecksumByConfiguration[$Key] -ne $Row.checksum) {
            $Issues += "Checksum mismatch across thread counts: $Key"
        }
    }
    else {
        $ChecksumByConfiguration[$Key] = $Row.checksum
    }

    $Row | Add-Member -NotePropertyName recomputed_speedup `
        -NotePropertyValue $RecomputedSpeedup -Force

    $Row | Add-Member -NotePropertyName audit_status `
        -NotePropertyValue "PASSED" -Force

    $AuditedRows += $Row
}

$OutputDirectory = "benchmarks/results/analysis"

New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null

$AuditedCsv = Join-Path $OutputDirectory "ready_queue_audited.csv"
$ReportPath = Join-Path $OutputDirectory "ready_queue_audit.md"

$AuditedRows |
    Export-Csv -LiteralPath $AuditedCsv -NoTypeInformation -Encoding UTF8

if ($Issues.Count -gt 0) {

    $Issues | ForEach-Object {
        Write-Host "[FAIL] $_" -ForegroundColor Red
    }

    throw "Benchmark integrity audit failed."
}

$Best = $AuditedRows |
    Sort-Object { [double]$_.recomputed_speedup } -Descending |
    Select-Object -First 1

$Worst = $AuditedRows |
    Sort-Object { [double]$_.recomputed_speedup } |
    Select-Object -First 1

$Configurations = $ChecksumByConfiguration.Count

$Report = @"
# Ready-Queue Benchmark Integrity Audit

## Audit status

PASSED

## Input

$InputCsv

## Dataset

- Benchmark records: $($Rows.Count)
- Distinct workload configurations: $Configurations
- Complete-task checks: PASSED
- Speedup arithmetic checks: PASSED
- Cross-thread checksum checks: PASSED

## Highest measured speedup

- Tasks: $($Best.tasks)
- Work per task: $($Best.work_per_task)
- Threads: $($Best.threads)
- Speedup: $($Best.recomputed_speedup)

## Lowest measured speedup

- Tasks: $($Worst.tasks)
- Work per task: $($Worst.work_per_task)
- Threads: $($Worst.threads)
- Speedup: $($Worst.recomputed_speedup)

## Interpretation

These results describe the ready-queue scheduler microbenchmark only.

They do not establish complete LKF/EKF acceleration.

The benchmark uses three repetitions. Results should be treated as exploratory,
particularly for sub-millisecond measurements.

A future performance study should increase repetitions, introduce warm-up
runs, and compare the scheduler against the existing OperationDAG implementation.

## Generated output

- ready_queue_audited.csv
- ready_queue_audit.md
"@

Set-Content -LiteralPath $ReportPath -Value $Report -Encoding UTF8

Write-Host "`n===== BENCHMARK AUDIT PASSED =====" -ForegroundColor Green
Write-Host "Records: $($Rows.Count)"
Write-Host "Configurations: $Configurations"
Write-Host "Best speedup: $($Best.recomputed_speedup)"
Write-Host "Audited CSV: $AuditedCsv"
Write-Host "Audit report: $ReportPath"
