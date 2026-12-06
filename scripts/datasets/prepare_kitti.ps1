param(
    [string]$DatasetRoot = "E:\LKF--EKF\datasets\KITTI_Tracking"
)
$ErrorActionPreference = "Stop"

if (!(Test-Path -LiteralPath $DatasetRoot -PathType Container)) {
    throw "KITTI directory does not exist: $DatasetRoot"
}

$Required = @("training", "testing")
foreach ($Name in $Required) {
    $Path = Join-Path $DatasetRoot $Name
    if (Test-Path -LiteralPath $Path -PathType Container) {
        Write-Host "FOUND: $Path" -ForegroundColor Green
    } else {
        Write-Warning "Missing expected directory: $Path"
    }
}

$Images = Get-ChildItem -LiteralPath $DatasetRoot -Recurse -File |
    Where-Object { $_.Extension -match '^\.(png|jpg|jpeg)$' }

$Labels = Get-ChildItem -LiteralPath $DatasetRoot -Recurse -File |
    Where-Object { $_.Name -match 'label|track|oxts' }

Write-Host "Image files: $($Images.Count)"
Write-Host "Label/track-related files: $($Labels.Count)"
Write-Host "Validation only: no dataset files were modified."
