param(
    [ValidateSet("original", "upgraded")]
    [string]$Variant = "original"
)
$ErrorActionPreference = "Stop"
$Project = "E:\LKF--EKF"

Write-Host "LKF execution preflight"
Write-Host "Variant: $Variant"

$Required = @(
    "src/lkf/original/cpu/lkf_original_cpu.cpp",
    "src/lkf/original/cpu/lkf_original_cpu_sequential.cpp",
    "src/lkf/upgraded/cpu/lkf_upgraded_cpu_parallel.cpp"
)

foreach ($Relative in $Required) {
    $Path = Join-Path $Project $Relative
    if (Test-Path -LiteralPath $Path -PathType Leaf) {
        Write-Host "FOUND: $Relative" -ForegroundColor Green
    } else {
        Write-Warning "Missing: $Relative"
    }
}

$CMake = Get-Command cmake -ErrorAction SilentlyContinue
if ($null -eq $CMake) {
    Write-Warning "CMake is not on PATH. No build was attempted."
} else {
    Write-Host "CMake found: $($CMake.Source)"
    Write-Host "Build target must be confirmed from the project's CMake configuration."
}

Write-Host "Preflight only. No executable was assumed or launched."
