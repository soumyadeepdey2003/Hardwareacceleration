$ErrorActionPreference = 'Stop'
Set-Location 'E:\LKF--EKF'

# Load Visual Studio x64 Developer Environment if cl.exe is not in PATH
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        $devCmd = Join-Path $vsPath 'Common7\Tools\VsDevCmd.bat'
        if (Test-Path $devCmd) {
            cmd /c "`"$devCmd`" -arch=x64 -host_arch=x64 && set" | ForEach-Object {
                if ($_ -match '^([^=]+)=(.*)$') {
                    [System.Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process')
                }
            }
        }
    }
}

New-Item -ItemType Directory -Force -Path 'results', 'benchmarks\results\processed' | Out-Null

Write-Host "=== 1. Configuring CMake (Ninja + Release + CUDA) ===" -ForegroundColor Cyan
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release

Write-Host "`n=== 2. Building All Libraries, Apps, Benchmarks & Tests ===" -ForegroundColor Cyan
cmake --build build --parallel

Write-Host "`n=== 3. Running CTest Verification Suites ===" -ForegroundColor Cyan
ctest --test-dir build --output-on-failure

Write-Host "`n=== 4. Running Full Filter Comparison & Adaptive Benchmarks ===" -ForegroundColor Cyan
.\build\run_all_benchmarks.exe benchmarks\results\processed\full_comparison_results.csv
.\build\adaptive_benchmark.exe

Write-Host "`n=== 5. Running Calibration Report Generator ===" -ForegroundColor Cyan
if (Test-Path .\build\calibration_main.exe) {
    .\build\calibration_main.exe
}

Write-Host "`nPipeline execution complete!" -ForegroundColor Green
