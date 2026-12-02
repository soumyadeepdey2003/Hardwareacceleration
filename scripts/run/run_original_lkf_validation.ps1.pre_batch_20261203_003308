$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Push-Location $Root

try {
    Write-Host "`n===== ORIGINAL LKF + OPERATION DAG VALIDATION =====" -ForegroundColor Cyan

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
        "-I."
    )

    $CommonSources = @(
        "src/common/operation_dag.cpp",
        "src/lkf/original/cpu/lkf_original_cpu_sequential.cpp",
        "src/lkf/original/cpu/lkf_original_cpu_parallel.cpp"
    )

    $Tests = @(
        @{
            Name = "operation_dag_runtime_validation"
            Source = "tests/common/operation_dag_runtime_validation.cpp"
            Sources = @("src/common/operation_dag.cpp")
        },
        @{
            Name = "original_lkf_validation"
            Source = "tests/lkf/original_lkf_validation.cpp"
            Sources = $CommonSources
        },
        @{
            Name = "original_lkf_edge_cases"
            Source = "tests/lkf/original_lkf_edge_cases.cpp"
            Sources = $CommonSources
        }
    )

    foreach ($Test in $Tests) {
        Write-Host "`n===== BUILD: $($Test.Name) =====" -ForegroundColor Yellow

        $Exe = Join-Path $BuildDirectory ($Test.Name + ".exe")

        $CompilerArgs = @()
        $CompilerArgs += $Flags
        $CompilerArgs += $Test.Sources
        $CompilerArgs += $Test.Source
        $CompilerArgs += @("-o", $Exe)

        & $Compiler @CompilerArgs

        if ($LASTEXITCODE -ne 0) {
            throw "Compilation failed: $($Test.Name)"
        }

        Write-Host "`n===== RUN: $($Test.Name) =====" -ForegroundColor Yellow

        & $Exe

        if ($LASTEXITCODE -ne 0) {
            throw "Test failed: $($Test.Name)"
        }
    }

    Write-Host "`n===== ALL ORIGINAL LKF VALIDATION TESTS PASSED =====" -ForegroundColor Green
}
finally {
    Pop-Location
}