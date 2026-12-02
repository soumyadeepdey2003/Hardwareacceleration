# LKF / Scheduler Integration API Audit

Generated: 2026-12-03 01:04:41

## Purpose

This report inventories the existing implementation interfaces before creating a Sequential vs OperationDAG vs ReadyQueue LKF comparison.
It does not modify algorithm implementations or change Kalman equations.

## Source inventory

Relevant source files discovered: **178**

| File | Type | Bytes |
|---|---:|---:|
| benchmarks\adaptive\adaptive_benchmark.cpp | .cpp | 0 |
| benchmarks\calibration\calibration_main.cpp | .cpp | 0 |
| benchmarks\calibration\cpu_calibration.cpp | .cpp | 0 |
| benchmarks\calibration\crossover_measurement.cpp | .cpp | 0 |
| benchmarks\calibration\gpu_calibration.cu | .cu | 0 |
| benchmarks\calibration\transfer_measurement.cu | .cu | 0 |
| benchmarks\common\operation_dag_benchmark.cpp | .cpp | 5145 |
| benchmarks\common\ready_queue_scheduler_benchmark.cpp | .cpp | 5600 |
| benchmarks\ekf\ekf_benchmark.cpp | .cpp | 0 |
| benchmarks\lkf\lkf_benchmark.cpp | .cpp | 0 |
| benchmarks\lkf\original_lkf_benchmark.cpp | .cpp | 2971 |
| include\common\constants.hpp | .hpp | 0 |
| include\common\error_handling.hpp | .hpp | 0 |
| include\common\lkf_types.hpp | .hpp | 2232 |
| include\common\math_utils.hpp | .hpp | 0 |
| include\common\matrix.hpp | .hpp | 0 |
| include\common\numerical_utils.hpp | .hpp | 0 |
| include\common\operation_dag.hpp | .hpp | 954 |
| include\common\ready_queue_scheduler.hpp | .hpp | 699 |
| include\common\timing.hpp | .hpp | 0 |
| include\common\types.hpp | .hpp | 0 |
| include\ekf\original\ekf_original.hpp | .hpp | 0 |
| include\ekf\original\steps\step_01_state_prediction.hpp | .hpp | 0 |
| include\ekf\original\steps\step_02_covariance_prediction.hpp | .hpp | 0 |
| include\ekf\original\steps\step_03_nonlinear_measurement_prediction.hpp | .hpp | 0 |
| include\ekf\original\steps\step_04_measurement_jacobian.hpp | .hpp | 0 |
| include\ekf\original\steps\step_05_innovation_calculation.hpp | .hpp | 0 |
| include\ekf\original\steps\step_06_innovation_covariance.hpp | .hpp | 0 |
| include\ekf\original\steps\step_07_kalman_gain.hpp | .hpp | 0 |
| include\ekf\original\steps\step_08_state_correction.hpp | .hpp | 0 |
| include\ekf\original\steps\step_09_joseph_covariance_correction.hpp | .hpp | 0 |
| include\ekf\original\steps\step_10_new_track_initialization.hpp | .hpp | 0 |
| include\ekf\upgraded\ekf_upgraded.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_01_state_prediction.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_02_covariance_prediction.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_03_nonlinear_measurement_prediction.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_04_measurement_jacobian.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_05_innovation_calculation.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_06_innovation_covariance.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_07_kalman_gain.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_08_state_correction.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_09_joseph_covariance_correction.hpp | .hpp | 0 |
| include\ekf\upgraded\steps\step_10_new_track_initialization.hpp | .hpp | 0 |
| include\lkf\lkf_original.hpp | .hpp | 703 |
| include\lkf\lkf_types.hpp | .hpp | 806 |
| include\lkf\original\lkf_original.hpp | .hpp | 0 |
| include\lkf\original\steps\step_01_state_prediction.hpp | .hpp | 0 |
| include\lkf\original\steps\step_02_covariance_prediction.hpp | .hpp | 0 |
| include\lkf\original\steps\step_03_innovation_calculation.hpp | .hpp | 0 |
| include\lkf\original\steps\step_04_innovation_covariance.hpp | .hpp | 0 |
| include\lkf\original\steps\step_05_kalman_gain.hpp | .hpp | 0 |
| include\lkf\original\steps\step_06_state_correction.hpp | .hpp | 0 |
| include\lkf\original\steps\step_07_joseph_covariance_correction.hpp | .hpp | 0 |
| include\lkf\upgraded\lkf_upgraded.hpp | .hpp | 0 |
| include\lkf\upgraded\steps\step_01_state_prediction.hpp | .hpp | 0 |
| include\lkf\upgraded\steps\step_02_covariance_prediction.hpp | .hpp | 0 |
| include\lkf\upgraded\steps\step_03_innovation_calculation.hpp | .hpp | 0 |
| include\lkf\upgraded\steps\step_04_innovation_covariance.hpp | .hpp | 0 |
| include\lkf\upgraded\steps\step_05_kalman_gain.hpp | .hpp | 0 |
| include\lkf\upgraded\steps\step_06_state_correction.hpp | .hpp | 0 |
| include\lkf\upgraded\steps\step_07_joseph_covariance_correction.hpp | .hpp | 0 |
| src\common\error_handling.cpp | .cpp | 0 |
| src\common\math_utils.cpp | .cpp | 0 |
| src\common\numerical_utils.cpp | .cpp | 0 |
| src\common\operation_dag.cpp | .cpp | 4348 |
| src\common\ready_queue_scheduler.cpp | .cpp | 5358 |
| src\common\timing.cpp | .cpp | 0 |
| src\ekf\original\cpu\ekf_original_cpu.cpp | .cpp | 0 |
| src\ekf\original\cpu\ekf_original_cpu_parallel.cpp | .cpp | 0 |
| src\ekf\original\cpu\ekf_original_cpu_sequential.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_01_state_prediction.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_02_covariance_prediction.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_03_nonlinear_measurement_prediction.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_04_measurement_jacobian.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_05_innovation_calculation.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_06_innovation_covariance.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_07_kalman_gain.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_08_state_correction.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_09_joseph_covariance_correction.cpp | .cpp | 0 |
| src\ekf\original\cpu\steps\step_10_new_track_initialization.cpp | .cpp | 0 |
| src\ekf\original\gpu\ekf_original_gpu.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_01_state_prediction.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_02_covariance_prediction.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_03_nonlinear_measurement_prediction.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_04_measurement_jacobian.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_05_innovation_calculation.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_06_innovation_covariance.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_07_kalman_gain.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_08_state_correction.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_09_joseph_covariance_correction.cu | .cu | 0 |
| src\ekf\original\gpu\steps\step_10_new_track_initialization.cu | .cu | 0 |
| src\ekf\upgraded\cpu\ekf_upgraded_cpu.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\ekf_upgraded_cpu_parallel.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\ekf_upgraded_cpu_sequential.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_01_state_prediction.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_02_covariance_prediction.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_03_nonlinear_measurement_prediction.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_04_measurement_jacobian.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_05_innovation_calculation.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_06_innovation_covariance.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_07_kalman_gain.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_08_state_correction.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_09_joseph_covariance_correction.cpp | .cpp | 0 |
| src\ekf\upgraded\cpu\steps\step_10_new_track_initialization.cpp | .cpp | 0 |
| src\ekf\upgraded\gpu\ekf_upgraded_gpu.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_01_state_prediction.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_02_covariance_prediction.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_03_nonlinear_measurement_prediction.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_04_measurement_jacobian.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_05_innovation_calculation.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_06_innovation_covariance.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_07_kalman_gain.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_08_state_correction.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_09_joseph_covariance_correction.cu | .cu | 0 |
| src\ekf\upgraded\gpu\steps\step_10_new_track_initialization.cu | .cu | 0 |
| src\lkf\original\cpu\lkf_original_cpu.cpp | .cpp | 0 |
| src\lkf\original\cpu\lkf_original_cpu_parallel.cpp | .cpp | 14478 |
| src\lkf\original\cpu\lkf_original_cpu_sequential.cpp | .cpp | 8475 |
| src\lkf\original\cpu\steps\covariance_prediction.cpp | .cpp | 4992 |
| src\lkf\original\cpu\steps\innovation.cpp | .cpp | 677 |
| src\lkf\original\cpu\steps\innovation_covariance.cpp | .cpp | 1098 |
| src\lkf\original\cpu\steps\joseph_covariance_correction.cpp | .cpp | 2717 |
| src\lkf\original\cpu\steps\kalman_gain.cpp | .cpp | 2595 |
| src\lkf\original\cpu\steps\state_correction.cpp | .cpp | 712 |
| src\lkf\original\cpu\steps\state_prediction.cpp | .cpp | 831 |
| src\lkf\original\cpu\steps\step_01_state_prediction.cpp | .cpp | 0 |
| src\lkf\original\cpu\steps\step_02_covariance_prediction.cpp | .cpp | 0 |
| src\lkf\original\cpu\steps\step_03_innovation_calculation.cpp | .cpp | 0 |
| src\lkf\original\cpu\steps\step_04_innovation_covariance.cpp | .cpp | 0 |
| src\lkf\original\cpu\steps\step_05_kalman_gain.cpp | .cpp | 0 |
| src\lkf\original\cpu\steps\step_06_state_correction.cpp | .cpp | 0 |
| src\lkf\original\cpu\steps\step_07_joseph_covariance_correction.cpp | .cpp | 0 |
| src\lkf\original\gpu\lkf_original_gpu.cu | .cu | 0 |
| src\lkf\original\gpu\steps\step_01_state_prediction.cu | .cu | 0 |
| src\lkf\original\gpu\steps\step_02_covariance_prediction.cu | .cu | 0 |
| src\lkf\original\gpu\steps\step_03_innovation_calculation.cu | .cu | 0 |
| src\lkf\original\gpu\steps\step_04_innovation_covariance.cu | .cu | 0 |
| src\lkf\original\gpu\steps\step_05_kalman_gain.cu | .cu | 0 |
| src\lkf\original\gpu\steps\step_06_state_correction.cu | .cu | 0 |
| src\lkf\original\gpu\steps\step_07_joseph_covariance_correction.cu | .cu | 0 |
| src\lkf\upgraded\cpu\lkf_upgraded_cpu.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\lkf_upgraded_cpu_parallel.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\lkf_upgraded_cpu_sequential.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\steps\step_01_state_prediction.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\steps\step_02_covariance_prediction.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\steps\step_03_innovation_calculation.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\steps\step_04_innovation_covariance.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\steps\step_05_kalman_gain.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\steps\step_06_state_correction.cpp | .cpp | 0 |
| src\lkf\upgraded\cpu\steps\step_07_joseph_covariance_correction.cpp | .cpp | 0 |
| src\lkf\upgraded\gpu\lkf_upgraded_gpu.cu | .cu | 0 |
| src\lkf\upgraded\gpu\steps\step_01_state_prediction.cu | .cu | 0 |
| src\lkf\upgraded\gpu\steps\step_02_covariance_prediction.cu | .cu | 0 |
| src\lkf\upgraded\gpu\steps\step_03_innovation_calculation.cu | .cu | 0 |
| src\lkf\upgraded\gpu\steps\step_04_innovation_covariance.cu | .cu | 0 |
| src\lkf\upgraded\gpu\steps\step_05_kalman_gain.cu | .cu | 0 |
| src\lkf\upgraded\gpu\steps\step_06_state_correction.cu | .cu | 0 |
| src\lkf\upgraded\gpu\steps\step_07_joseph_covariance_correction.cu | .cu | 0 |
| tests\common\operation_dag_runtime_validation.cpp | .cpp | 2976 |
| tests\common\operation_dag_test.cpp | .cpp | 2227 |
| tests\common\operation_dag_validation_test.cpp | .cpp | 2886 |
| tests\common\ready_queue_scheduler_stress_test.cpp | .cpp | 3075 |
| tests\common\ready_queue_scheduler_test.cpp | .cpp | 4423 |
| tests\common\test_matrix.cpp | .cpp | 0 |
| tests\common\test_numerical_utils.cpp | .cpp | 0 |
| tests\ekf\original\test_ekf_original.cpp | .cpp | 0 |
| tests\ekf\upgraded\test_ekf_equivalence.cpp | .cpp | 0 |
| tests\ekf\upgraded\test_ekf_upgraded.cpp | .cpp | 0 |
| tests\lkf\original\lkf_original_correction_test.cpp | .cpp | 2522 |
| tests\lkf\original\lkf_original_stages_smoke.cpp | .cpp | 4151 |
| tests\lkf\original\test_lkf_original.cpp | .cpp | 0 |
| tests\lkf\original_lkf_edge_cases.cpp | .cpp | 3208 |
| tests\lkf\original_lkf_reference_validation.cpp | .cpp | 10528 |
| tests\lkf\original_lkf_validation.cpp | .cpp | 4710 |
| tests\lkf\reference\lkf_original_reference.cpp | .cpp | 8691 |
| tests\lkf\reference\lkf_original_reference.hpp | .hpp | 467 |
| tests\lkf\upgraded\test_lkf_equivalence.cpp | .cpp | 0 |
| tests\lkf\upgraded\test_lkf_upgraded.cpp | .cpp | 0 |

## Relevant declarations

The following are source lines matching relevant class, structure, type, or function declaration patterns. They are discovery evidence, not a claim that every match is a public API.

- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:15** — `using opdag::ready_queue::Scheduler;`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:16** — `using opdag::ready_queue::Task;`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:67** — `static double run_sequential(const std::vector<Task>& tasks) {`
- **benchmarks\lkf\original_lkf_benchmark.cpp:9** — `using namespace kf::lkf;`
- **include\common\lkf_types.hpp:9** — `struct LkfState {`
- **include\common\lkf_types.hpp:14** — `struct LkfCovariance {`
- **include\common\lkf_types.hpp:23** — `struct LkfMeasurement {`
- **include\common\lkf_types.hpp:29** — `struct LkfInnovation {`
- **include\common\lkf_types.hpp:33** — `struct LkfInnovationCovariance {`
- **include\common\lkf_types.hpp:41** — `using kf::common::LkfState;`
- **include\common\lkf_types.hpp:42** — `using kf::common::LkfCovariance;`
- **include\common\lkf_types.hpp:43** — `using kf::common::LkfMeasurement;`
- **include\common\lkf_types.hpp:44** — `using kf::common::LkfInnovation;`
- **include\common\lkf_types.hpp:45** — `using kf::common::LkfInnovationCovariance;`
- **include\common\lkf_types.hpp:79** — `struct LkfKalmanGain {`
- **include\common\lkf_types.hpp:86** — `using kf::common::LkfKalmanGain;`
- **include\common\operation_dag.hpp:10** — `class OperationDAG {`
- **include\common\operation_dag.hpp:12** — `using TaskId = std::size_t;`
- **include\common\operation_dag.hpp:27** — `void execute(std::size_t worker_count = 0) const;`
- **include\common\ready_queue_scheduler.hpp:10** — `struct Task {`
- **include\common\ready_queue_scheduler.hpp:21** — `class Scheduler {`
- **include\lkf\lkf_types.hpp:14** — `using Covariance  = std::array<double, STATE_DIM * STATE_DIM>;`
- **include\lkf\lkf_types.hpp:15** — `using MeasurementVector = std::array<double, MEAS_DIM>;`
- **include\lkf\lkf_types.hpp:16** — `using MeasurementCovariance = std::array<double, MEAS_DIM * MEAS_DIM>;`
- **include\lkf\lkf_types.hpp:23** — `struct Measurement {`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:14** — `using DAG = kf::common::OperationDAG;`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:15** — `using TaskId = DAG::TaskId;`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:58** — `void execute(std::size_t workers)`
- **tests\common\operation_dag_runtime_validation.cpp:10** — `using kf::common::OperationDAG;`
- **tests\common\operation_dag_test.cpp:8** — `using kf::common::OperationDAG;`
- **tests\common\operation_dag_validation_test.cpp:8** — `using kf::common::OperationDAG;`
- **tests\common\ready_queue_scheduler_stress_test.cpp:10** — `using opdag::ready_queue::Scheduler;`
- **tests\common\ready_queue_scheduler_stress_test.cpp:11** — `using opdag::ready_queue::Task;`
- **tests\common\ready_queue_scheduler_test.cpp:11** — `using opdag::ready_queue::Scheduler;`
- **tests\common\ready_queue_scheduler_test.cpp:12** — `using opdag::ready_queue::Task;`
- **tests\common\ready_queue_scheduler_test.cpp:32** — `static void test_dependency_chain() {`
- **tests\common\ready_queue_scheduler_test.cpp:101** — `static void test_unknown_dependency() {`
- **tests\common\ready_queue_scheduler_test.cpp:173** — `static void test_task_exception() {`
- **tests\lkf\original\lkf_original_correction_test.cpp:7** — `using namespace kf::lkf::original;`
- **tests\lkf\original\lkf_original_stages_smoke.cpp:8** — `using namespace kf::lkf::original;`
- **tests\lkf\original_lkf_edge_cases.cpp:9** — `using namespace kf::lkf;`
- **tests\lkf\original_lkf_edge_cases.cpp:16** — `bool test_singular_innovation_is_transactional()`
- **tests\lkf\original_lkf_edge_cases.cpp:75** — `bool test_nonfinite_measurement_does_not_mutate()`
- **tests\lkf\original_lkf_reference_validation.cpp:14** — `using namespace kf::lkf;`
- **tests\lkf\original_lkf_reference_validation.cpp:119** — `Measurement make_random_measurement(std::mt19937_64& generator)`
- **tests\lkf\original_lkf_reference_validation.cpp:134** — `bool covariance_is_symmetric(const Track& track, int test_id)`
- **tests\lkf\original_lkf_validation.cpp:10** — `using namespace kf::lkf;`
- **tests\lkf\original_lkf_validation.cpp:66** — `bool test_matched_measurement()`
- **tests\lkf\original_lkf_validation.cpp:98** — `bool test_missing_measurement()`

## Include dependencies

- **benchmarks\common\operation_dag_benchmark.cpp:1** — `#include "common/operation_dag.hpp"`
- **benchmarks\common\operation_dag_benchmark.cpp:3** — `#include <algorithm>`
- **benchmarks\common\operation_dag_benchmark.cpp:4** — `#include <chrono>`
- **benchmarks\common\operation_dag_benchmark.cpp:5** — `#include <cstddef>`
- **benchmarks\common\operation_dag_benchmark.cpp:6** — `#include <cstdint>`
- **benchmarks\common\operation_dag_benchmark.cpp:7** — `#include <fstream>`
- **benchmarks\common\operation_dag_benchmark.cpp:8** — `#include <iomanip>`
- **benchmarks\common\operation_dag_benchmark.cpp:9** — `#include <iostream>`
- **benchmarks\common\operation_dag_benchmark.cpp:10** — `#include <numeric>`
- **benchmarks\common\operation_dag_benchmark.cpp:11** — `#include <stdexcept>`
- **benchmarks\common\operation_dag_benchmark.cpp:12** — `#include <string>`
- **benchmarks\common\operation_dag_benchmark.cpp:13** — `#include <thread>`
- **benchmarks\common\operation_dag_benchmark.cpp:14** — `#include <vector>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:1** — `#include "common/ready_queue_scheduler.hpp"`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:3** — `#include <algorithm>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:4** — `#include <atomic>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:5** — `#include <chrono>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:6** — `#include <cstdint>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:7** — `#include <cstdlib>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:8** — `#include <filesystem>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:9** — `#include <fstream>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:10** — `#include <iomanip>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:11** — `#include <iostream>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:12** — `#include <string>`
- **benchmarks\common\ready_queue_scheduler_benchmark.cpp:13** — `#include <vector>`
- **benchmarks\lkf\original_lkf_benchmark.cpp:1** — `#include "lkf/lkf_original.hpp"`
- **benchmarks\lkf\original_lkf_benchmark.cpp:3** — `#include <chrono>`
- **benchmarks\lkf\original_lkf_benchmark.cpp:4** — `#include <cstdlib>`
- **benchmarks\lkf\original_lkf_benchmark.cpp:5** — `#include <iomanip>`
- **benchmarks\lkf\original_lkf_benchmark.cpp:6** — `#include <iostream>`
- **benchmarks\lkf\original_lkf_benchmark.cpp:7** — `#include <vector>`
- **include\common\lkf_types.hpp:3** — `#include <array>`
- **include\common\operation_dag.hpp:3** — `#include <cstddef>`
- **include\common\operation_dag.hpp:4** — `#include <functional>`
- **include\common\operation_dag.hpp:5** — `#include <string>`
- **include\common\operation_dag.hpp:6** — `#include <vector>`
- **include\common\ready_queue_scheduler.hpp:3** — `#include <cstddef>`
- **include\common\ready_queue_scheduler.hpp:4** — `#include <functional>`
- **include\common\ready_queue_scheduler.hpp:5** — `#include <vector>`
- **include\lkf\lkf_original.hpp:4** — `#include "lkf/lkf_types.hpp"`
- **include\lkf\lkf_original.hpp:6** — `#include <cstddef>`
- **include\lkf\lkf_types.hpp:4** — `#include <array>`
- **include\lkf\lkf_types.hpp:5** — `#include <cstddef>`
- **src\common\operation_dag.cpp:1** — `#include "common/operation_dag.hpp"`
- **src\common\operation_dag.cpp:3** — `#include <algorithm>`
- **src\common\operation_dag.cpp:4** — `#include <condition_variable>`
- **src\common\operation_dag.cpp:5** — `#include <exception>`
- **src\common\operation_dag.cpp:6** — `#include <mutex>`
- **src\common\operation_dag.cpp:7** — `#include <queue>`
- **src\common\operation_dag.cpp:8** — `#include <stdexcept>`
- **src\common\operation_dag.cpp:9** — `#include <thread>`
- **src\common\operation_dag.cpp:10** — `#include <unordered_set>`
- **src\common\operation_dag.cpp:11** — `#include <utility>`
- **src\common\ready_queue_scheduler.cpp:1** — `#include "common/ready_queue_scheduler.hpp"`
- **src\common\ready_queue_scheduler.cpp:3** — `#include <algorithm>`
- **src\common\ready_queue_scheduler.cpp:4** — `#include <chrono>`
- **src\common\ready_queue_scheduler.cpp:5** — `#include <condition_variable>`
- **src\common\ready_queue_scheduler.cpp:6** — `#include <exception>`
- **src\common\ready_queue_scheduler.cpp:7** — `#include <mutex>`
- **src\common\ready_queue_scheduler.cpp:8** — `#include <queue>`
- **src\common\ready_queue_scheduler.cpp:9** — `#include <stdexcept>`
- **src\common\ready_queue_scheduler.cpp:10** — `#include <thread>`
- **src\common\ready_queue_scheduler.cpp:11** — `#include <unordered_map>`
- **src\common\ready_queue_scheduler.cpp:12** — `#include <utility>`
- **src\common\ready_queue_scheduler.cpp:13** — `#include <vector>`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:1** — `#include "lkf/lkf_original.hpp"`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:2** — `#include "common/operation_dag.hpp"`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:4** — `#include <array>`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:5** — `#include <cmath>`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:6** — `#include <memory>`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:7** — `#include <optional>`
- **src\lkf\original\cpu\lkf_original_cpu_parallel.cpp:8** — `#include <vector>`
- **src\lkf\original\cpu\lkf_original_cpu_sequential.cpp:1** — `#include "lkf/lkf_original.hpp"`
- **src\lkf\original\cpu\lkf_original_cpu_sequential.cpp:3** — `#include <algorithm>`
- **src\lkf\original\cpu\lkf_original_cpu_sequential.cpp:4** — `#include <cmath>`
- **src\lkf\original\cpu\lkf_original_cpu_sequential.cpp:5** — `#include <limits>`
- **src\lkf\original\cpu\steps\covariance_prediction.cpp:1** — `#include "common/lkf_types.hpp"`
- **src\lkf\original\cpu\steps\innovation.cpp:1** — `#include "common/lkf_types.hpp"`
- **src\lkf\original\cpu\steps\innovation_covariance.cpp:1** — `#include "common/lkf_types.hpp"`
- **src\lkf\original\cpu\steps\joseph_covariance_correction.cpp:1** — `#include "common/lkf_types.hpp"`
- **src\lkf\original\cpu\steps\kalman_gain.cpp:1** — `#include "common/lkf_types.hpp"`
- **src\lkf\original\cpu\steps\kalman_gain.cpp:2** — `#include <cmath>`
- **src\lkf\original\cpu\steps\state_correction.cpp:1** — `#include "common/lkf_types.hpp"`
- **src\lkf\original\cpu\steps\state_prediction.cpp:1** — `#include "common/lkf_types.hpp"`
- **tests\common\operation_dag_runtime_validation.cpp:1** — `#include "common/operation_dag.hpp"`
- **tests\common\operation_dag_runtime_validation.cpp:3** — `#include <atomic>`
- **tests\common\operation_dag_runtime_validation.cpp:4** — `#include <cstdlib>`
- **tests\common\operation_dag_runtime_validation.cpp:5** — `#include <iostream>`
- **tests\common\operation_dag_runtime_validation.cpp:6** — `#include <stdexcept>`
- **tests\common\operation_dag_test.cpp:1** — `#include "common/operation_dag.hpp"`
- **tests\common\operation_dag_test.cpp:3** — `#include <atomic>`
- **tests\common\operation_dag_test.cpp:4** — `#include <cassert>`
- **tests\common\operation_dag_test.cpp:5** — `#include <iostream>`
- **tests\common\operation_dag_test.cpp:6** — `#include <stdexcept>`
- **tests\common\operation_dag_validation_test.cpp:1** — `#include "common/operation_dag.hpp"`
- **tests\common\operation_dag_validation_test.cpp:3** — `#include <cassert>`
- **tests\common\operation_dag_validation_test.cpp:4** — `#include <iostream>`
- **tests\common\operation_dag_validation_test.cpp:5** — `#include <stdexcept>`
- **tests\common\operation_dag_validation_test.cpp:6** — `#include <vector>`
- **tests\common\ready_queue_scheduler_stress_test.cpp:1** — `#include "common/ready_queue_scheduler.hpp"`
- **tests\common\ready_queue_scheduler_stress_test.cpp:3** — `#include <atomic>`
- **tests\common\ready_queue_scheduler_stress_test.cpp:4** — `#include <cstddef>`
- **tests\common\ready_queue_scheduler_stress_test.cpp:5** — `#include <iostream>`
- **tests\common\ready_queue_scheduler_stress_test.cpp:6** — `#include <memory>`
- **tests\common\ready_queue_scheduler_stress_test.cpp:7** — `#include <string>`
- **tests\common\ready_queue_scheduler_stress_test.cpp:8** — `#include <vector>`
- **tests\common\ready_queue_scheduler_test.cpp:1** — `#include "common/ready_queue_scheduler.hpp"`
- **tests\common\ready_queue_scheduler_test.cpp:3** — `#include <atomic>`
- **tests\common\ready_queue_scheduler_test.cpp:4** — `#include <exception>`
- **tests\common\ready_queue_scheduler_test.cpp:5** — `#include <iostream>`
- **tests\common\ready_queue_scheduler_test.cpp:6** — `#include <memory>`
- **tests\common\ready_queue_scheduler_test.cpp:7** — `#include <stdexcept>`
- **tests\common\ready_queue_scheduler_test.cpp:8** — `#include <string>`
- **tests\common\ready_queue_scheduler_test.cpp:9** — `#include <vector>`
- **tests\lkf\original\lkf_original_correction_test.cpp:1** — `#include "common/lkf_types.hpp"`
- **tests\lkf\original\lkf_original_correction_test.cpp:3** — `#include <cmath>`
- **tests\lkf\original\lkf_original_correction_test.cpp:4** — `#include <iostream>`
- **tests\lkf\original\lkf_original_stages_smoke.cpp:1** — `#include "common/lkf_types.hpp"`
- **tests\lkf\original\lkf_original_stages_smoke.cpp:3** — `#include <cmath>`
- **tests\lkf\original\lkf_original_stages_smoke.cpp:4** — `#include <iomanip>`
- **tests\lkf\original\lkf_original_stages_smoke.cpp:5** — `#include <iostream>`
- **tests\lkf\original_lkf_edge_cases.cpp:1** — `#include "lkf/lkf_original.hpp"`
- **tests\lkf\original_lkf_edge_cases.cpp:3** — `#include <cstdlib>`
- **tests\lkf\original_lkf_edge_cases.cpp:4** — `#include <iostream>`
- **tests\lkf\original_lkf_edge_cases.cpp:5** — `#include <limits>`
- **tests\lkf\original_lkf_reference_validation.cpp:1** — `#include "lkf/lkf_original.hpp"`
- **tests\lkf\original_lkf_reference_validation.cpp:2** — `#include "reference/lkf_original_reference.hpp"`
- **tests\lkf\original_lkf_reference_validation.cpp:4** — `#include <algorithm>`
- **tests\lkf\original_lkf_reference_validation.cpp:5** — `#include <array>`
- **tests\lkf\original_lkf_reference_validation.cpp:6** — `#include <cmath>`
- **tests\lkf\original_lkf_reference_validation.cpp:7** — `#include <cstdlib>`
- **tests\lkf\original_lkf_reference_validation.cpp:8** — `#include <iostream>`
- **tests\lkf\original_lkf_reference_validation.cpp:9** — `#include <limits>`
- **tests\lkf\original_lkf_reference_validation.cpp:10** — `#include <random>`
- **tests\lkf\original_lkf_validation.cpp:1** — `#include "lkf/lkf_original.hpp"`
- **tests\lkf\original_lkf_validation.cpp:3** — `#include <cmath>`
- **tests\lkf\original_lkf_validation.cpp:4** — `#include <cstdlib>`
- **tests\lkf\original_lkf_validation.cpp:5** — `#include <iomanip>`
- **tests\lkf\original_lkf_validation.cpp:6** — `#include <iostream>`
- **tests\lkf\reference\lkf_original_reference.cpp:1** — `#include "lkf_original_reference.hpp"`
- **tests\lkf\reference\lkf_original_reference.cpp:3** — `#include <algorithm>`
- **tests\lkf\reference\lkf_original_reference.cpp:4** — `#include <array>`
- **tests\lkf\reference\lkf_original_reference.cpp:5** — `#include <cmath>`
- **tests\lkf\reference\lkf_original_reference.cpp:6** — `#include <cstddef>`
- **tests\lkf\reference\lkf_original_reference.hpp:4** — `#include "lkf/lkf_types.hpp"`

## Integration decision gates

Before implementing the three-way LKF comparison:

1. Identify the exact original sequential LKF entry point and its input/output types.
2. Identify the existing OperationDAG execution API and its dependency representation.
3. Identify the ReadyQueue Scheduler task API and its dependency representation.
4. Confirm whether the original LKF update is represented as one indivisible task or as mathematically independent operations.
5. Preserve every true data dependency, including prediction-to-innovation, innovation-to-gain, and gain-to-state/covariance update dependencies.
6. Use identical initial states, measurements, parameters, and track counts for every implementation.
7. Compare numerical outputs before recording performance.
8. Measure scheduler construction and execution overhead separately where possible.

## Benchmark fairness requirements

- Same compiler, optimization flags, input data, and validation tolerance.
- Warm-up before timed repetitions.
- Multiple repetitions; report median and spread, not only the best result.
- Separate single-track and multi-track tests.
- Include small workloads where scheduling overhead may dominate.
- Do not describe scheduler microbenchmark speedup as LKF speedup.
- Do not alter or replace the mathematically faithful original LKF.

## Audit output

- Source inventory: `benchmarks/results/analysis/lkf_scheduler_api_inventory.csv`
- API/dependency report: `docs/integration/lkf_scheduler_api_audit.md`

## Limitation

This is a text-pattern discovery audit. It does not prove runtime equivalence, thread safety, or benchmark correctness. Those require compilation, code-level integration, and numerical validation.
