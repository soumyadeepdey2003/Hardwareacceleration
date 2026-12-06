$ErrorActionPreference = "Stop"
$Project = "E:\LKF--EKF"

Write-Host "CPU/GPU calibration preflight"

$Checks = @(
    "src/adaptive/workload_model.cpp",
    "src/adaptive/crossover_measurement.cpp",
    "benchmarks/calibration/cpu_calibration.cpp",
    "benchmarks/calibration/gpu_calibration.cu",
    "benchmarks/calibration/transfer_measurement.cu"
)

foreach ($Relative in $Checks) {
    $Path = Join-Path $Project $Relative
    if (Test-Path -LiteralPath $Path -PathType Leaf) {
        $Size = (Get-Item -LiteralPath $Path).Length
        if ($Size -gt 0) {
            Write-Host "READY: $Relative" -ForegroundColor Green
        } else {
            Write-Warning "EMPTY: $Relative"
        }
    } else {
        Write-Warning "MISSING: $Relative"
    }
}

Write-Host ""
Write-Host "Calibration must compare CPU time with GPU end-to-end time."
Write-Host "GPU kernel-only time must be recorded separately."
Write-Host "Preflight only: no calibration measurements were fabricated."
