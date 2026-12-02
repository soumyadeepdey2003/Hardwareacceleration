# Ready-Queue Scheduler — Batch 3

## Objective

This batch adds a dependency-aware CPU ready-queue scheduler as a separate
component. It does not replace the existing OperationDAG implementation
or modify the original LKF equations.

## Execution model

Each task has:

- A unique task ID.
- A list of prerequisite task IDs.
- An operation represented by a callable function.

A task becomes eligible only when all its prerequisites have completed.

The scheduler:

1. Validates task IDs and dependency references.
2. Builds successor lists and indegree counts.
3. Detects cycles before starting workers.
4. Places zero-indegree tasks into a ready queue.
5. Runs eligible tasks on worker threads.
6. Releases successors when their prerequisite count reaches zero.
7. Propagates task exceptions to the caller.

## Files

- `include/common/ready_queue_scheduler.hpp`
- `src/common/ready_queue_scheduler.cpp`
- `tests/common/ready_queue_scheduler_test.cpp`
- `benchmarks/common/ready_queue_scheduler_benchmark.cpp`
- `scripts/run/run_ready_queue_scheduler.ps1`

## Benchmark design

The benchmark generates layered directed acyclic graphs.

Each task in a layer depends on all tasks in the preceding layer.
Tasks in the first layer are independent.

The benchmark varies:

- Layer width: 8 and 32.
- Layer depth: 8 and 16.
- Work per task: 1,000 and 10,000 iterations.
- Worker count: 1, 2, 4 and 8.
- Repetitions: 3, with the median reported.

The sequential baseline executes the same task operations in topological
insertion order.

The ready-queue measurement includes worker creation and scheduler overhead.
The sequential measurement does not create worker threads. This is intentional:
the benchmark measures the practical cost of using this scheduler.

## Output

`benchmarks/results/raw/ready_queue_scheduler.csv`

The CSV contains task count, graph dimensions, work size, thread count,
sequential median, ready-queue median, speedup, completed task count and
checksum.

## Interpretation

Speedup is:

`sequential_median_ms / ready_queue_median_ms`

- Above 1.0: ready-queue execution was faster for that configuration.
- Equal to 1.0: approximately equal measured time.
- Below 1.0: scheduler execution was slower.

Do not assume that more threads always improve performance.

Small tasks can be dominated by queue synchronization and thread startup.
Narrow graphs may expose insufficient parallelism.
Long dependency chains limit available concurrency.
Wider graphs can expose more independent work.

## Correctness boundaries

The tests cover:

- Empty graph.
- A 1,000-task dependency chain.
- 256 independent tasks.
- Unknown dependency IDs.
- Duplicate task IDs.
- Cyclic dependencies.
- Exception propagation.

The benchmark is a scheduler microbenchmark, not an LKF application
benchmark. It must not be used to claim that the complete LKF or EKF
algorithm is faster.

## Reproduction

From the repository root:

`powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\scripts\run\run_ready_queue_scheduler.ps1"`

The execution-policy option applies to this PowerShell process. It does not
permanently change the machine-wide execution policy.

## Next engineering step

Integrate the scheduler only behind an explicitly selected execution path.
Preserve the sequential LKF baseline and compare complete update results
before measuring end-to-end performance. Do not split arithmetic operations
whose data dependencies require ordered execution.
