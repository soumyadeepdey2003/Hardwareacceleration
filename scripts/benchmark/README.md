# Original LKF CPU Benchmark Infrastructure

Run from the repository root:

bash scripts/benchmark/run_original_lkf_cpu.sh

Hardware information:

benchmarks/results/analysis/hardware_info.txt

Benchmark console output:

benchmarks/results/raw/original_lkf_cpu_console.log

The benchmark runner compiles the existing original
sequential and parallel CPU implementations.

It does not modify their mathematical equations.

CSV analysis utilities are provided separately.
They require a populated CSV with the documented schema.
