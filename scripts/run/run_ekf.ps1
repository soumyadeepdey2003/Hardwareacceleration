param(
    [ValidateSet("original", "upgraded")]
    [string]$Variant = "original"
)
$ErrorActionPreference = "Stop"
$Project = "E:\LKF--EKF"

Write-Host "EKF execution preflight"
Write-Host "Variant: $Variant"

$Required = @(
    "src/ekf/original/cpu/ekf_original_cpu_sequential.cpp",
    "src/ekf/original/cpu/ekf_original_cpu_parallel.cpp",
    "src/ekf/upgraded/cpu/ekf_upgraded_cpu_sequential.cpp",
    "src/ekf/upgraded/cpu/ekf_upgraded_cpu_parallel.cpp"
)

foreach ($Relative in $Required) {
    $Path = Join-Path $Project $Relative
    if (Test-Path -LiteralPath $Path -PathType Leaf) {
        Write-Host "FOUND: $Relative" -ForegroundColor Green
    } else {
        Write-Warning "Missing: $Relative"
    }
}

if (Get-Command cmake -ErrorAction SilentlyContinue) {
    Write-Host "CMake is available."
} else {
    Write-Warning "CMake is not on PATH."
}

Write-Host "Preflight only. No executable was assumed or launched."
