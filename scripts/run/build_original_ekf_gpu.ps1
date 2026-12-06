$ErrorActionPreference = "Stop"

$Root = (Resolve-Path "$PSScriptRoot\..\..").Path
Set-Location $Root

$Nvcc = Get-Command nvcc.exe -ErrorAction SilentlyContinue
if (!$Nvcc) { throw "NVCC unavailable." }

if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    throw "MSVC compiler unavailable. Use Developer PowerShell."
}

New-Item -ItemType Directory -Force build | Out-Null

& $Nvcc.Source -std=c++17 -I include `
    -c src/ekf/original/gpu/ekf_original_gpu.cu `
    -o build/ekf_original_gpu.obj

if ($LASTEXITCODE -ne 0) {
    throw "Original EKF CUDA compilation failed."
}

Write-Host "Original EKF GPU translation unit compiled successfully."
