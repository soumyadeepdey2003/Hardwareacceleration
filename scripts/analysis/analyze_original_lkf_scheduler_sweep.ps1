param(
    [Parameter(Mandatory=$true)]
    [string]$InputCsv,

    [Parameter(Mandatory=$true)]
    [string]$ReportPath
)

$ErrorActionPreference = "Stop"

if (!(Test-Path -LiteralPath $InputCsv -PathType Leaf)) {
    throw "Aggregate CSV not found."
}

$Rows = @(Import-Csv -LiteralPath $InputCsv)

if ($Rows.Count -eq 0) {
    throw "Aggregate CSV contains no records."
}

$Required = @(
    "tracks",
    "workers",
    "path",
    "median_ms",
    "min_ms",
    "max_ms",
    "updates_per_second",
    "checksum"
)

foreach ($Column in $Required) {
    if ($Rows[0].PSObject.Properties.Name -notcontains $Column) {
        throw "Missing CSV column: $Column"
    }
}

$ExpectedPaths = @(
    "sequential",
    "operation_dag_track_tasks",
    "ready_queue_track_tasks"
)

$Groups = @(
    $Rows | Group-Object {
        "$($_.tracks)|$($_.workers)"
    }
)

$Report = New-Object 'System.Collections.Generic.List[string]'

$Report.Add("# Batch 7 - Original LKF Scheduler Scaling")
$Report.Add("")
$Report.Add("## Experimental scope")
$Report.Add("")
$Report.Add("This experiment compares three execution paths using the original LKF update.")
$Report.Add("")
$Report.Add("- Sequential original LKF")
$Report.Add("- OperationDAG track-level scheduler")
$Report.Add("- ReadyQueue track-level scheduler")
$Report.Add("")
$Report.Add("No filter equations were changed.")
$Report.Add("")
$Report.Add("## Validation")
$Report.Add("")

$Failures = 0

foreach ($Group in $Groups) {

    $Parts = $Group.Name -split '\|'

    $TrackCount = [int]$Parts[0]
    $WorkerCount = [int]$Parts[1]

    $GroupRows = @($Group.Group)

    foreach ($Path in $ExpectedPaths) {

        $Matches = @(
            $GroupRows | Where-Object {
                $_.path -eq $Path
            }
        )

        if ($Matches.Count -ne 1) {
            $Failures++

            $Report.Add(
                "[FAIL] tracks=$TrackCount workers=$WorkerCount path=$Path records=$($Matches.Count)"
            )
        }
    }

    if ($GroupRows.Count -ne 3) {
        $Failures++
        continue
    }

    $Checksums = @(
        $GroupRows | ForEach-Object {
            [double]::Parse(
                $_.checksum,
                [Globalization.CultureInfo]::InvariantCulture
            )
        }
    )

    $Difference = (
        ($Checksums | Measure-Object -Maximum).Maximum -
        ($Checksums | Measure-Object -Minimum).Minimum
    )

    $Scale = [Math]::Max(
        1.0,
        [Math]::Abs(
            ($Checksums | Measure-Object -Maximum).Maximum
        )
    )

    if ($Difference -gt (1.0e-8 * $Scale)) {
        $Failures++

        $Report.Add(
            "[FAIL] Checksum mismatch: tracks=$TrackCount workers=$WorkerCount"
        )
    }
}

if ($Failures -eq 0) {
    $Report.Add("[PASS] All workload/worker groups contain exactly three execution paths.")
    $Report.Add("[PASS] Checksums agree within the configured tolerance.")
}

$Report.Add("")
$Report.Add("## Benchmark results")
$Report.Add("")
$Report.Add("| Tracks | Workers | Path | Median ms | Updates/s | Speedup | Overhead % |")
$Report.Add("|---:|---:|---|---:|---:|---:|---:|")

$SortedRows = @(
    $Rows | Sort-Object `
        @{Expression={[int]$_.tracks}}, `
        @{Expression={[int]$_.workers}}, `
        @{Expression={$_.path}}
)

foreach ($Row in $SortedRows) {

    $TrackCount = [int]$Row.tracks
    $WorkerCount = [int]$Row.workers
    $Median = [double]$Row.median_ms
    $Rate = [double]$Row.updates_per_second

    $GroupRows = @(
        $Rows | Where-Object {
            [int]$_.tracks -eq $TrackCount -and
            [int]$_.workers -eq $WorkerCount
        }
    )

    $Sequential = @(
        $GroupRows | Where-Object {
            $_.path -eq "sequential"
        }
    )

    if ($Sequential.Count -ne 1 -or $Median -le 0) {
        $Failures++
        continue
    }

    $SequentialMs = [double]$Sequential[0].median_ms

    if ($SequentialMs -le 0) {
        $Failures++
        continue
    }

    $Speedup = $SequentialMs / $Median
    $Overhead = (($Median / $SequentialMs) - 1.0) * 100.0

    $Report.Add(
        "| $TrackCount | $WorkerCount | $($Row.path) | $($Median.ToString('F8')) | $($Rate.ToString('F2')) | $($Speedup.ToString('F4')) | $($Overhead.ToString('F2')) |"
    )
}

$Report.Add("")
$Report.Add("## Interpretation")
$Report.Add("")
$Report.Add("- Speedup above 1.0 means faster than sequential execution.")
$Report.Add("- Speedup below 1.0 means slower than sequential execution.")
$Report.Add("- Scheduler overhead includes task creation and synchronization.")
$Report.Add("- Worker count alone does not guarantee acceleration.")
$Report.Add("")
$Report.Add("## Limitations")
$Report.Add("")
$Report.Add("- CPU scheduler experiment only.")
$Report.Add("- No GPU execution measured.")
$Report.Add("- No energy or battery measurements.")
$Report.Add("- No CPU/GPU crossover established.")
$Report.Add("- Results depend on hardware, compiler and workload.")
$Report.Add("")
$Report.Add("## Reproducibility")
$Report.Add("")
$Report.Add("Original raw CSV measurements are retained separately.")
$Report.Add("This report is generated from the aggregate CSV.")
$Report.Add("No benchmark rerun is required for this analysis.")
$Report.Add("")

if ($Failures -ne 0) {
    throw "Analysis validation failed: $Failures failure(s)."
}

$Directory = Split-Path -Parent $ReportPath

New-Item -ItemType Directory -Force -Path $Directory |
    Out-Null

[System.IO.File]::WriteAllLines(
    $ReportPath,
    $Report.ToArray(),
    (New-Object System.Text.UTF8Encoding($true))
)

Write-Host ""
Write-Host "Records: $($Rows.Count)"
Write-Host "Workload/worker groups: $($Groups.Count)"
Write-Host "Validation failures: $Failures"
Write-Host "Report: $ReportPath"
Write-Host "[PASS] Batch 7 analysis completed."