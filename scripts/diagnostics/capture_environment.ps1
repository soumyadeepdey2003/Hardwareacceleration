$ErrorActionPreference = "Continue"

$Root = (Get-Location).Path
$OutputDirectory = Join-Path $Root "results\environment"

New-Item -ItemType Directory -Path $OutputDirectory -Force |
    Out-Null

$Timestamp = Get-Date -Format "yyyyMMdd_HHmmss"
$OutputFile = Join-Path $OutputDirectory "environment_$Timestamp.json"

$Data = [ordered]@{
    capture_timestamp = (Get-Date).ToString("o")
    computer_name = $env:COMPUTERNAME
    operating_system = $null
    processor = $null
    logical_processors = $null
    total_physical_memory_bytes = $null
    powershell_version = $PSVersionTable.PSVersion.ToString()
    architecture = $env:PROCESSOR_ARCHITECTURE
    compiler = $null
    cuda_compiler = $null
    nvidia_smi = $null
    gpu_information = @()
    git_version = $null
    git_commit = $null
    git_branch = $null
}

try {
    $OS = Get-CimInstance Win32_OperatingSystem
    $CPU = Get-CimInstance Win32_Processor

    $Data.operating_system = $OS.Caption
    $Data.processor = ($CPU.Name -join "; ")
    $Data.logical_processors = ($CPU.NumberOfLogicalProcessors |
        Measure-Object -Sum).Sum
    $Data.total_physical_memory_bytes = [int64]$OS.TotalVisibleMemorySize * 1024
}
catch {
    Write-Warning "Could not obtain complete OS hardware information."
}

$CompilerCandidates = @(
    "C:\MinGW\bin\g++.exe",
    "C:\mingw64\bin\g++.exe"
)

foreach ($Candidate in $CompilerCandidates) {
    if (Test-Path $Candidate) {
        $Data.compiler = $Candidate
        break
    }
}

if (!$Data.compiler) {
    $Compiler = Get-Command g++ -ErrorAction SilentlyContinue
    if ($Compiler) {
        $Data.compiler = $Compiler.Source
    }
}

$Nvcc = Get-Command nvcc -ErrorAction SilentlyContinue

if ($Nvcc) {
    $Data.cuda_compiler = $Nvcc.Source
}
elseif (Test-Path "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.5\bin\nvcc.exe") {
    $Data.cuda_compiler = "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.5\bin\nvcc.exe"
}

$Smi = Get-Command nvidia-smi -ErrorAction SilentlyContinue

if ($Smi) {
    $Data.nvidia_smi = $Smi.Source

    $Data.gpu_information = @(
        & nvidia-smi --query-gpu=name,memory.total,compute_cap,driver_version --format=csv,noheader 2>$null
    )
}

$Git = Get-Command git -ErrorAction SilentlyContinue

if ($Git) {
    $Data.git_version = (& git --version 2>$null | Out-String).Trim()
    $Data.git_commit = (& git rev-parse HEAD 2>$null | Out-String).Trim()
    $Data.git_branch = (& git branch --show-current 2>$null | Out-String).Trim()
}

$Data | ConvertTo-Json -Depth 6 |
    Set-Content -LiteralPath $OutputFile -Encoding UTF8

Write-Host "`nENVIRONMENT CAPTURE COMPLETED" -ForegroundColor Green
Write-Host "Output: $OutputFile"

if ($Data.compiler) {
    Write-Host "Compiler: $($Data.compiler)"
}
if ($Data.cuda_compiler) {
    Write-Host "CUDA: $($Data.cuda_compiler)"
}