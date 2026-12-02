$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Push-Location $Root

try {
    Write-Host "`n===== ORIGINAL LKF FULL VALIDATION GATE =====" -ForegroundColor Cyan
    Write-Host "Root: $Root"

    $CompilerCommand = Get-Command g++ -ErrorAction Stop
    $Compiler = $CompilerCommand.Source

    if ([string]::IsNullOrWhiteSpace($Compiler)) {
        $Compiler = $CompilerCommand.Name
    }

    Write-Host "Compiler: $Compiler"

    $BuildDirectory = Join-Path $Root "build\original_lkf"
    New-Item -ItemType Directory -Force -Path $BuildDirectory | Out-Null

    $Flags = @(
        "-std=c++17",
        "-O2",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        "-pthread",
        "-Iinclude",
        "-Itests"
    )

    $CommonSources = @(
        "src/common/operation_dag.cpp",
        "src/lkf/original/cpu/lkf_original_cpu_sequential.cpp",
        "src/lkf/original/cpu/lkf_original_cpu_parallel.cpp"
    )

    $Targets = @(
        @{
            Name = "operation_dag_runtime_validation"
            Sources = @(
                "src/common/operation_dag.cpp",
                "tests/common/operation_dag_runtime_validation.cpp"
            )
        },
        @{
            Name = "original_lkf_validation"
            Sources = $CommonSources + @(
                "tests/lkf/original_lkf_validation.cpp"
            )
        },
        @{
            Name = "original_lkf_edge_cases"
            Sources = $CommonSources + @(
                "tests/lkf/original_lkf_edge_cases.cpp"
            )
        },
        @{
            Name = "original_lkf_reference_validation"
            Sources = $CommonSources + @(
                "tests/lkf/reference/lkf_original_reference.cpp",
                "tests/lkf/original_lkf_reference_validation.cpp"
            )
        }
    )

    foreach ($Target in $Targets) {
        $Missing = @()

        foreach ($Source in $Target.Sources) {
            if (!(Test-Path -LiteralPath $Source)) {
                $Missing += $Source
            }
        }

        if ($Missing.Count -gt 0) {
            throw ("Missing required source file(s) for {0}: {1}" -f
                $Target.Name, ($Missing -join ", "))
        }

        $Exe = Join-Path $BuildDirectory ($Target.Name + ".exe")

        Write-Host "`n===== BUILD: $($Target.Name) =====" -ForegroundColor Yellow

        $CompilerArgs = @()
        $CompilerArgs += $Flags
        $CompilerArgs += $Target.Sources
        $CompilerArgs += @("-o", $Exe)

        & $Compiler @CompilerArgs

        if ($LASTEXITCODE -ne 0) {
            throw "Compilation failed: $($Target.Name)"
        }

        Write-Host "`n===== RUN: $($Target.Name) =====" -ForegroundColor Yellow

        & $Exe

        if ($LASTEXITCODE -ne 0) {
            throw "Test executable failed: $($Target.Name)"
        }
    }

    Write-Host "`n===== ALL ORIGINAL LKF VALIDATION TARGETS PASSED =====" -ForegroundColor Green
    Write-Host "No performance claim has been made by this validation run."
}
finally {
    Pop-Location
}