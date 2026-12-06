$ErrorActionPreference = "Stop"

$Root = (Resolve-Path "$PSScriptRoot\..\..").Path
Set-Location $Root

$Nvcc = Get-Command nvcc.exe -ErrorAction SilentlyContinue
if (!$Nvcc) {
    throw "NVCC not found. Configure CUDA Toolkit first."
}

$Compiler = Get-Command cl.exe -ErrorAction SilentlyContinue
if (!$Compiler) {
    throw "MSVC cl.exe not found. Run from Visual Studio Developer PowerShell."
}

New-Item -ItemType Directory -Force build | Out-Null

Write-Host "Building original EKF GPU device test..."

& $Nvcc.Source -std=c++17 `
    tests/ekf/original/test_ekf_gpu_device.cu `
    -o build/ekf_gpu_device_test.exe

if ($LASTEXITCODE -ne 0) {
    throw "Device test compilation failed."
}

& build/ekf_gpu_device_test.exe
$Code = $LASTEXITCODE

if ($Code -eq 77) {
    Write-Warning "CUDA test skipped: no device."
    exit 77
}

if ($Code -ne 0) {
    throw "CUDA device test failed."
}

Write-Host "CUDA device test passed."
