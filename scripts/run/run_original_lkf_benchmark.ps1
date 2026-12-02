$ErrorActionPreference = "Stop"

$Root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Push-Location $Root

try {
    $CompilerCommand = Get-Command g++ -ErrorAction Stop
    $Compiler = $CompilerCommand.Source

    if ([string]::IsNullOrWhiteSpace($Compiler)) {
        $Compiler = $CompilerCommand.Name
    }

    $BuildDirectory = Join-Path $Root "build\original_lkf"
    $ResultsDirectory = Join-Path $Root "benchmarks\results"

    New-Item -ItemType Directory -Force -Path $BuildDirectory, $ResultsDirectory |
        Out-Null

    $Exe = Join-Path $BuildDirectory "original_lkf_benchmark.exe"

    $CompilerArgs = @(
        "-std=c++17",
        "-O2",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        "-pthread",
        "-Iinclude",
        "-I.",
        "src/common/operation_dag.cpp",
        "src/lkf/original/cpu/lkf_original_cpu_sequential.cpp",
        "src/lkf/original/cpu/lkf_original_cpu_parallel.cpp",
        "benchmarks/lkf/original_lkf_benchmark.cpp",
        "-o",
        $Exe
    )

    & $Compiler @CompilerArgs

    if ($LASTEXITCODE -ne 0) {
        throw "Original LKF benchmark compilation failed."
    }

    & $Exe @args

    if ($LASTEXITCODE -ne 0) {
        throw "Original LKF benchmark execution failed."
    }
}
finally {
    Pop-Location
}