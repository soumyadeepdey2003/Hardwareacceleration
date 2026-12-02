$ErrorActionPreference = "Stop"

$Root = (Get-Location).Path

$OutputDirectory = Join-Path $Root "results\inventory"

New-Item -ItemType Directory -Path $OutputDirectory -Force |
    Out-Null

$Timestamp = Get-Date -Format "yyyyMMdd_HHmmss"

$OutputFile = Join-Path $OutputDirectory "repository_inventory_$Timestamp.csv"

$ExcludedDirectories = @(
    ".git",
    "node_modules"
)

$Files = Get-ChildItem -LiteralPath $Root -Recurse -File -Force |
    Where-Object {
        $Relative = $_.FullName.Substring($Root.Length).
            TrimStart([char]'\')

        $Parts = $Relative -split '[\\/]'

        $Excluded = $false

        foreach ($Part in $Parts) {
            if ($ExcludedDirectories -contains $Part) {
                $Excluded = $true
                break
            }
        }

        !$Excluded
    }

$Records = foreach ($File in $Files) {

    $RelativePath = $File.FullName.Substring($Root.Length).
        TrimStart([char]'\')

    [PSCustomObject]@{
        RelativePath = $RelativePath
        Extension = $File.Extension
        SizeBytes = $File.Length
        LastModified = $File.LastWriteTime.ToString("o")
    }
}

$Records |
    Export-Csv -LiteralPath $OutputFile -NoTypeInformation -Encoding UTF8

Write-Host "`nREPOSITORY INVENTORY COMPLETED" -ForegroundColor Green
Write-Host "Files discovered: $($Records.Count)"
Write-Host "Output: $OutputFile"

Write-Host "`nExtension summary:" -ForegroundColor Cyan

$Records |
    Group-Object Extension |
    Sort-Object Count -Descending |
    Select-Object Name, Count |
    Format-Table -AutoSize