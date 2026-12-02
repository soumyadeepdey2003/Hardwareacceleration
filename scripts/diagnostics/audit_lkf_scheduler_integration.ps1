$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Set-Location $Root

$OutputDir = Join-Path $Root "docs\integration"
$CsvDir = Join-Path $Root "benchmarks\results\analysis"

New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
New-Item -ItemType Directory -Path $CsvDir -Force | Out-Null

$ReportPath = Join-Path $OutputDir "lkf_scheduler_api_audit.md"
$CsvPath = Join-Path $CsvDir "lkf_scheduler_api_inventory.csv"

if (Test-Path $ReportPath) {
    throw "Audit report already exists. Refusing to overwrite: $ReportPath"
}
if (Test-Path $CsvPath) {
    throw "Audit CSV already exists. Refusing to overwrite: $CsvPath"
}

$SearchRoots = @(
    "include\common",
    "include\lkf",
    "include\ekf",
    "src\common",
    "src\lkf",
    "src\ekf",
    "tests\common",
    "tests\lkf",
    "tests\ekf",
    "benchmarks"
)

$Files = @()
foreach ($RelativeRoot in $SearchRoots) {
    $Path = Join-Path $Root $RelativeRoot
    if (Test-Path -LiteralPath $Path) {
        $Files += Get-ChildItem -LiteralPath $Path -Recurse -File |
            Where-Object {
                $_.Extension -in @(".h", ".hpp", ".cpp", ".cc", ".c", ".cu")
            }
    }
}

$Files = @($Files | Sort-Object FullName -Unique)

if ($Files.Count -eq 0) {
    throw "No relevant C/C++ source files were found in the expected project directories."
}

$Inventory = @()
$IncludeLines = @()
$DeclarationLines = @()

$DeclarationPattern = '^\s*(class|struct|enum\s+class|using|typedef)\s+|^\s*([A-Za-z_][\w:<>,*&\s]+)\s+[A-Za-z_]\w*\s*\([^;]*\)\s*(const\s*)?(noexcept\s*)?(;|\{|$)'

$RelevantPattern = '(?i)(lkf|ekf|operation.?dag|ready.?queue|scheduler|predict|update|correct|measurement|covariance|innovation|kalman|execute|dependency|task)'

foreach ($File in $Files) {
    $Relative = $File.FullName.Substring($Root.Length).TrimStart("\")
    $LineNumber = 0

    foreach ($Line in Get-Content -LiteralPath $File.FullName) {
        $LineNumber++

        if ($Line -match '^\s*#\s*include') {
            $IncludeLines += [PSCustomObject]@{
                File = $Relative
                Line = $LineNumber
                Text = $Line.Trim()
            }
        }

        if (($Line -match $DeclarationPattern) -and
            ($Line -match $RelevantPattern)) {
            $DeclarationLines += [PSCustomObject]@{
                File = $Relative
                Line = $LineNumber
                Text = $Line.Trim()
            }
        }
    }

    $Inventory += [PSCustomObject]@{
        File = $Relative
        Extension = $File.Extension
        Bytes = $File.Length
        LastWriteTime = $File.LastWriteTime.ToString("yyyy-MM-dd HH:mm:ss")
    }
}

$Inventory | Export-Csv -LiteralPath $CsvPath -NoTypeInformation -Encoding UTF8

$Lines = [System.Collections.Generic.List[string]]::new()

$Lines.Add("# LKF / Scheduler Integration API Audit")
$Lines.Add("")
$Lines.Add("Generated: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
$Lines.Add("")
$Lines.Add("## Purpose")
$Lines.Add("")
$Lines.Add("This report inventories the existing implementation interfaces before creating a Sequential vs OperationDAG vs ReadyQueue LKF comparison.")
$Lines.Add("It does not modify algorithm implementations or change Kalman equations.")
$Lines.Add("")
$Lines.Add("## Source inventory")
$Lines.Add("")
$Lines.Add("Relevant source files discovered: **$($Files.Count)**")
$Lines.Add("")
$Lines.Add("| File | Type | Bytes |")
$Lines.Add("|---|---:|---:|")

foreach ($Item in $Inventory) {
    $Lines.Add("| $($Item.File) | $($Item.Extension) | $($Item.Bytes) |")
}

$Lines.Add("")
$Lines.Add("## Relevant declarations")
$Lines.Add("")
$Lines.Add("The following are source lines matching relevant class, structure, type, or function declaration patterns. They are discovery evidence, not a claim that every match is a public API.")
$Lines.Add("")

if ($DeclarationLines.Count -eq 0) {
    $Lines.Add("No declarations matched the discovery patterns. Inspect the source inventory and headers manually before integration.")
} else {
    foreach ($Item in $DeclarationLines) {
        $SafeText = $Item.Text.Replace("|", "\|")
        $Lines.Add("- **$($Item.File):$($Item.Line)** — ``$SafeText``")
    }
}

$Lines.Add("")
$Lines.Add("## Include dependencies")
$Lines.Add("")

foreach ($Item in $IncludeLines) {
    $Lines.Add("- **$($Item.File):$($Item.Line)** — ``$($Item.Text)``")
}

$Lines.Add("")
$Lines.Add("## Integration decision gates")
$Lines.Add("")
$Lines.Add("Before implementing the three-way LKF comparison:")
$Lines.Add("")
$Lines.Add("1. Identify the exact original sequential LKF entry point and its input/output types.")
$Lines.Add("2. Identify the existing OperationDAG execution API and its dependency representation.")
$Lines.Add("3. Identify the ReadyQueue Scheduler task API and its dependency representation.")
$Lines.Add("4. Confirm whether the original LKF update is represented as one indivisible task or as mathematically independent operations.")
$Lines.Add("5. Preserve every true data dependency, including prediction-to-innovation, innovation-to-gain, and gain-to-state/covariance update dependencies.")
$Lines.Add("6. Use identical initial states, measurements, parameters, and track counts for every implementation.")
$Lines.Add("7. Compare numerical outputs before recording performance.")
$Lines.Add("8. Measure scheduler construction and execution overhead separately where possible.")
$Lines.Add("")
$Lines.Add("## Benchmark fairness requirements")
$Lines.Add("")
$Lines.Add("- Same compiler, optimization flags, input data, and validation tolerance.")
$Lines.Add("- Warm-up before timed repetitions.")
$Lines.Add("- Multiple repetitions; report median and spread, not only the best result.")
$Lines.Add("- Separate single-track and multi-track tests.")
$Lines.Add("- Include small workloads where scheduling overhead may dominate.")
$Lines.Add("- Do not describe scheduler microbenchmark speedup as LKF speedup.")
$Lines.Add("- Do not alter or replace the mathematically faithful original LKF.")
$Lines.Add("")
$Lines.Add("## Audit output")
$Lines.Add("")
$Lines.Add("- Source inventory: ``benchmarks/results/analysis/lkf_scheduler_api_inventory.csv``")
$Lines.Add("- API/dependency report: ``docs/integration/lkf_scheduler_api_audit.md``")
$Lines.Add("")
$Lines.Add("## Limitation")
$Lines.Add("")
$Lines.Add("This is a text-pattern discovery audit. It does not prove runtime equivalence, thread safety, or benchmark correctness. Those require compilation, code-level integration, and numerical validation.")

Set-Content -LiteralPath $ReportPath -Value $Lines -Encoding UTF8

Write-Host "`n===== API AUDIT SUMMARY =====" -ForegroundColor Cyan
Write-Host "Source files: $($Files.Count)"
Write-Host "Relevant declarations: $($DeclarationLines.Count)"
Write-Host "Include directives: $($IncludeLines.Count)"
Write-Host "CSV: $CsvPath"
Write-Host "Report: $ReportPath"
Write-Host "`nAPI audit completed." -ForegroundColor Green
