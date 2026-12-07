$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path))
Set-Location $Root
$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
cmd /c "`"$vcvars`" && cmake -S . -B build_cpu -G `"Ninja`" -DCMAKE_BUILD_TYPE=Release -DLKF_EKF_ENABLE_CUDA=OFF && cmake --build build_cpu"
