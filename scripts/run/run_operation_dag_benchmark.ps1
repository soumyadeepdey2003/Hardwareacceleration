$ErrorActionPreference = "Stop"

$Root = (Get-Location).Path

New-Item -ItemType Directory -Force `
    ".\build", `
    ".\benchmarks\results\raw" | Out-Null

Write-Host "Building DAG validation test..."

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic `
    -pthread `
    -I ".\include" `
    ".\src\common\operation_dag.cpp" `
    ".\tests\common\operation_dag_validation_test.cpp" `
    -o ".\build\operation_dag_validation.exe"

if ($LASTEXITCODE -ne 0) {
    throw "Validation compilation failed."
}

Write-Host "Running DAG validation..."

& ".\build\operation_dag_validation.exe"

if ($LASTEXITCODE -ne 0) {
    throw "DAG validation failed."
}

Write-Host "Building DAG benchmark..."

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic `
    -pthread `
    -I ".\include" `
    ".\src\common\operation_dag.cpp" `
    ".\benchmarks\common\operation_dag_benchmark.cpp" `
    -o ".\build\operation_dag_benchmark.exe"

if ($LASTEXITCODE -ne 0) {
    throw "Benchmark compilation failed."
}

Write-Host "Running DAG benchmark..."

& ".\build\operation_dag_benchmark.exe" `
    ".\benchmarks\results\raw\operation_dag_benchmark.csv"

if ($LASTEXITCODE -ne 0) {
    throw "Benchmark execution failed."
}

Write-Host ""
Write-Host "BATCH 2 COMPLETED SUCCESSFULLY" -ForegroundColor Green
Write-Host "CSV: benchmarks/results/raw/operation_dag_benchmark.csv"
