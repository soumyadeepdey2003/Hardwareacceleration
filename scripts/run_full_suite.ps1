$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
Set-Location $Root

$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $vcvars)) {
    $vcvars = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
}

if (Test-Path 'build\CMakeCache.txt') {
    $cache = Get-Content 'build\CMakeCache.txt' -Raw
    if ($cache -notmatch 'CMAKE_GENERATOR:INTERNAL=Ninja') {
        Remove-Item -Recurse -Force 'build'
    }
}

New-Item -ItemType Directory -Force -Path 'benchmarks\results\processed' | Out-Null

$cmd = "`"$vcvars`" && cmake -S . -B build -G `"Ninja`" -DCMAKE_BUILD_TYPE=Release && cmake --build build && ctest --test-dir build --output-on-failure && build\run_all_benchmarks.exe benchmarks\results\processed\full_comparison_results.csv"
cmd /c $cmd
