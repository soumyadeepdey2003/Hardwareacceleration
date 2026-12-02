$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Set-Location $Root

Write-Host "`n===== BATCH 5 VALIDATION =====" -ForegroundColor Cyan

Write-Host "`n[1/1] Auditing actual LKF and scheduler interfaces..." -ForegroundColor Yellow

& powershell.exe -NoProfile -ExecutionPolicy Bypass `
    -File ".\scripts\diagnostics\audit_lkf_scheduler_integration.ps1"

if ($LASTEXITCODE -ne 0) {
    throw "LKF/scheduler API audit failed with exit code $LASTEXITCODE"
}

$Required = @(
    "docs\integration\lkf_scheduler_api_audit.md",
    "benchmarks\results\analysis\lkf_scheduler_api_inventory.csv"
)

foreach ($File in $Required) {
    if (!(Test-Path -LiteralPath $File)) {
        throw "Expected audit output is missing: $File"
    }
}

Write-Host "`n===== BATCH 5 AUDIT PASSED =====" -ForegroundColor Green
