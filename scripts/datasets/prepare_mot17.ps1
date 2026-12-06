param(
    [string]$DatasetRoot = "E:\LKF--EKF\datasets\MOT17"
)
$ErrorActionPreference = "Stop"

if (!(Test-Path -LiteralPath $DatasetRoot -PathType Container)) {
    throw "MOT17 directory does not exist: $DatasetRoot"
}

$Sequences = Get-ChildItem -LiteralPath $DatasetRoot -Directory
if ($Sequences.Count -eq 0) {
    Write-Warning "No sequence directories found."
}

foreach ($Sequence in $Sequences) {
    $Img1 = Join-Path $Sequence.FullName "img1"
    $Det = Join-Path $Sequence.FullName "det"
    $Gt = Join-Path $Sequence.FullName "gt"

    $ImageCount = 0
    if (Test-Path -LiteralPath $Img1) {
        $ImageCount = (Get-ChildItem -LiteralPath $Img1 -File -ErrorAction SilentlyContinue).Count
    }

    [PSCustomObject]@{
        Sequence = $Sequence.Name
        Images = $ImageCount
        HasDet = Test-Path -LiteralPath $Det
        HasGroundTruth = Test-Path -LiteralPath $Gt
    }
}

Write-Host "MOT17 validation completed. No files were modified."
