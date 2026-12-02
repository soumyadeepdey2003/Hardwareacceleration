# Operation-Level Parallelism

## Purpose

The LKF/EKF implementation uses atomic arithmetic operations as the
basic units of work.

An individual addition, subtraction, multiplication, division, or
other explicitly defined primitive operation is a task. A complete
multi-operation equation must not automatically be treated as one
indivisible task.

## Dependency policy

1. Independent operations may execute concurrently.
2. A dependent operation must wait for every required predecessor.
3. Shared data must not be concurrently modified without a valid
   synchronization or ownership strategy.
4. Parallelism must not change the mathematical dependency order.
5. A larger number of tasks does not necessarily mean better
   performance.

## Current implementation

`OperationDAG` provides:

- Explicit task dependencies.
- Concurrent execution of ready tasks.
- Dependency-controlled scheduling.
- Exception propagation to the calling thread.
- A configurable worker count.

## Important limitation

This is a general CPU scheduling prototype. It is not yet the
production LKF/EKF scheduler.

Fine-grained scheduling can cost more than the arithmetic itself.
The implementation must therefore be benchmarked against ordinary
sequential and coarse-grained parallel implementations.

GPU scheduling, device transfer, kernel launch overhead, and
hardware-specific calibration are separate implementation stages.
