param(
    [int]$Warmup = 2,
    [int]$Repetitions = 7
)
$ErrorActionPreference='Stop'
$Root=(Get-Location).Path
if (!(Test-Path "$Root\CMakeLists.txt")) { throw "Run from project root." }
$Nvcc=(Get-Command nvcc.exe -ErrorAction Stop).Source
if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    throw "MSVC cl.exe missing. Run from x64 Native Tools Command Prompt for Visual Studio."
}
New-Item -ItemType Directory -Force build,benchmarks\results | Out-Null

$Common=@(
    '-std=c++17',
    '-Iinclude',
    'src/lkf/original/gpu/lkf_original_gpu.cu',
    'src/lkf/original/cpu/lkf_original_cpu_sequential.cpp'
)

Write-Host "`n[1/3] Build GPU validation" -ForegroundColor Cyan
& $Nvcc @Common 'tests/lkf/original/original_lkf_gpu_test.cpp' -o 'build/original_lkf_gpu_test.exe'
if ($LASTEXITCODE -ne 0) { throw "Validation build failed: nvcc exit $LASTEXITCODE" }

Write-Host "`n[2/3] Run CPU/GPU validation" -ForegroundColor Cyan
& 'build/original_lkf_gpu_test.exe'
$TestExit=$LASTEXITCODE
if ($TestExit -eq 77) { throw "GPU validation skipped: no CUDA device. This is not a pass." }
if ($TestExit -ne 0) { throw "GPU validation failed: exit $TestExit" }

Write-Host "`n[3/3] Build and run GPU benchmark" -ForegroundColor Cyan
& $Nvcc @Common 'benchmarks/lkf/original_lkf_gpu_batch_benchmark.cpp' -o 'build/original_lkf_gpu_batch_benchmark.exe'
if ($LASTEXITCODE -ne 0) { throw "Benchmark build failed: nvcc exit $LASTEXITCODE" }

& 'build/original_lkf_gpu_batch_benchmark.exe' --warmup $Warmup --repetitions $Repetitions --csv 'benchmarks/results/original_lkf_gpu_batch.csv'
if ($LASTEXITCODE -ne 0) { throw "Benchmark failed: exit $LASTEXITCODE" }

$Csv='benchmarks/results/original_lkf_gpu_batch.csv'
if (!(Test-Path $Csv)) { throw "CSV was not generated." }
$Rows=Import-Csv $Csv
if ($Rows.Count -ne 6) { throw "Expected 6 workload rows; found $($Rows.Count)." }
foreach ($row in $Rows) {
    if ([double]$row.kernel_ms -lt 0 -or [double]$row.end_to_end_ms -le 0) {
        throw "Invalid timing row for track_count=$($row.track_count)"
    }
}

Write-Host "`nBATCH 10 GPU VALIDATION AND BENCHMARK PASSED" -ForegroundColor Green
Write-Host "CSV: $Csv"
$Rows | Format-Table -AutoSize
