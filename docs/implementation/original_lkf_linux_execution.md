# Original LKF: Ubuntu Execution

## Purpose

Provide reproducible Linux compilation and execution
for the Original LKF CPU implementation.

## Implementations

1. Sequential CPU.
2. OperationDAG parallel CPU.

## Compiler

GCC-compatible C++17 compiler.

## Compilation options

-std=c++17
-O2
-Wall
-Wextra
-Wpedantic
-pthread

## Validation

Run:

scripts/run/run_original_lkf_validation.sh

The validation runner builds and executes:

1. OperationDAG runtime validation.
2. Original LKF numerical validation.
3. Original LKF edge-case validation.

## Benchmark

Run:

scripts/run/run_original_lkf_benchmark.sh

Environment variables:

WORKERS=4
REPETITIONS=9
MAX_TRACKS=8

Example:

WORKERS=4 REPETITIONS=9 MAX_TRACKS=8 \
scripts/run/run_original_lkf_benchmark.sh

## Output

build/original_lkf/

benchmarks/results/

## Research integrity

Compilation success does not establish numerical correctness.

Numerical correctness does not establish performance.

Performance claims require repeated measurements and
equivalent numerical outputs.

OperationDAG scheduling overhead must remain included
when reporting end-to-end parallel CPU performance.
