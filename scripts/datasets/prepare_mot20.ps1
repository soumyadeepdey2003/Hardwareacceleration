param(
    [string]$DatasetRoot = "E:\LKF--EKF\datasets\MOT20"
)
$ErrorActionPreference = "Stop"

if (!(Test-Path -LiteralPath $DatasetRoot -PathType Container)) {
    throw "MOT20 directory does not exist: $DatasetRoot"
}

$Sequences = Get-ChildItem -LiteralPath $DatasetRoot -Directory
foreach ($Sequence in $Sequences) {
    $Img1 = Join-Path $Sequence.FullName "img1"
    $Gt = Join-Path $Sequence.FullName "gt"

    $ImageCount = 0
    if (Test-Path -LiteralPath $Img1) {
        $ImageCount = (Get-ChildItem -LiteralPath $Img1 -File -ErrorAction SilentlyContinue).Count
    }

    Write-Host ("{0}: images={1}, ground_truth={2}" -f
        $Sequence.Name,
        $ImageCount,
        (Test-Path -LiteralPath $Gt))
}

Write-Host "MOT20 validation completed. No files were modified."
