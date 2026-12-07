#include "calibration/calibration_runner.hpp"
#include "common/timing.hpp"
#include "ekf/original/ekf_original.hpp"
#include "ekf/upgraded/ekf_upgraded.hpp"

#ifdef LKF_EKF_HAS_CUDA
#include "ekf/original/ekf_original_gpu.hpp"
#include "ekf/upgraded/ekf_upgraded_gpu.hpp"
#endif

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t batch_size = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 4096u;
    const std::string mode = (argc > 2) ? argv[2] : "upgraded";

    kf::calibration::CalibrationConfig cal_cfg{};
    cal_cfg.batch_sizes = {64, 256, 1024, 4096, 16384};
    cal_cfg.warmup_runs = 1;
    cal_cfg.timed_runs = 2;

    const auto report = kf::calibration::run_calibration_suite(cal_cfg);
    const auto& xover = (mode == "original")
        ? report.ekf_original_crossover
        : report.ekf_upgraded_crossover;

    const bool use_gpu = report.device.cuda_available &&
                         xover.gpu_end_to_end_crossover_batch > 0 &&
                         batch_size >= xover.gpu_end_to_end_crossover_batch;
    const bool use_parallel = !use_gpu &&
                              xover.cpu_parallel_crossover_batch > 0 &&
                              batch_size >= xover.cpu_parallel_crossover_batch;

    std::string backend = "CPU_SEQUENTIAL";
    double elapsed_ms = 0.0;
    double sample_x = 0.0;

    if (mode == "original") {
        const double dt = 0.05;
        const double accel_std = 0.5;

        std::vector<kf::common::EkfTrack> in_tracks(batch_size);
        std::vector<kf::common::EkfTrack> out_tracks(batch_size);
        std::vector<kf::common::EkfMeasurement> meas(batch_size);

        for (std::size_t i = 0; i < batch_size; ++i) {
            const double x = 120.0 + static_cast<double>(i % 64) * 1.5;
            const double y = 80.0 + static_cast<double>(i / 64) * 1.5;
            const double z = 30.0;
            in_tracks[i].state.value = {x, y, z, 3.0, -2.0, 0.5};
            in_tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
            in_tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};

            const double horiz = std::hypot(x, y);
            const double range = std::hypot(horiz, z);
            meas[i].valid = true;
            meas[i].value = {range, std::atan2(y, x), std::atan2(z, horiz)};
            meas[i].R = {0.5, 0.0, 0.0, 0.0, 1.0e-4, 0.0, 0.0, 0.0, 1.0e-4};
        }

#ifdef LKF_EKF_HAS_CUDA
        if (use_gpu && kf::ekf::upgraded::upgraded_cuda_available()) {
            backend = "CUDA_GPU";
            const kf::ekf::original::GpuBatchOptions opts{dt, accel_std};
            kf::common::Stopwatch sw;
            if (kf::ekf::original::original_ekf_gpu_batch(
                    in_tracks.data(), meas.data(), out_tracks.data(), batch_size, opts) != cudaSuccess) {
                std::cerr << "Adaptive EKF Original CUDA execution failed.\n";
                return 1;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = out_tracks[0].state.value[0];
        } else
#endif
        if (use_parallel) {
            backend = "CPU_PARALLEL";
            kf::common::Stopwatch sw;
            if (!kf::ekf::original::original_parallel_step(
                    in_tracks.data(), meas.data(), batch_size, dt, accel_std, out_tracks.data())) {
                std::cerr << "Adaptive EKF Original CPU parallel execution failed.\n";
                return 1;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = out_tracks[0].state.value[0];
        } else {
            backend = "CPU_SEQUENTIAL";
            kf::common::Stopwatch sw;
            for (std::size_t i = 0; i < batch_size; ++i) {
                if (!kf::ekf::original::original_sequential_step(in_tracks[i], meas[i], dt, accel_std)) {
                    std::cerr << "Adaptive EKF Original CPU sequential execution failed.\n";
                    return 1;
                }
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = in_tracks[0].state.value[0];
        }
    } else {
        const kf::ekf::upgraded::Parameters params{0.05, 0.5};

        std::vector<kf::common::EkfTrack> in_tracks(batch_size);
        std::vector<kf::common::EkfTrack> out_tracks(batch_size);
        std::vector<kf::common::EkfMeasurement> meas(batch_size);

        for (std::size_t i = 0; i < batch_size; ++i) {
            const double x = 120.0 + static_cast<double>(i % 64) * 1.5;
            const double y = 80.0 + static_cast<double>(i / 64) * 1.5;
            const double z = 30.0;
            in_tracks[i].state.value = {x, y, z, 3.0, -2.0, 0.5};
            in_tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
            in_tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};

            const double horiz = std::hypot(x, y);
            const double range = std::hypot(horiz, z);
            meas[i].valid = true;
            meas[i].value = {range, std::atan2(y, x), std::atan2(z, horiz)};
            meas[i].R = {0.5, 0.0, 0.0, 0.0, 1.0e-4, 0.0, 0.0, 0.0, 1.0e-4};
        }

#ifdef LKF_EKF_HAS_CUDA
        if (use_gpu && kf::ekf::upgraded::upgraded_cuda_available()) {
            backend = "CUDA_GPU";
            kf::common::Stopwatch sw;
            if (!kf::ekf::upgraded::upgraded_batch_cuda(in_tracks, meas, params, out_tracks, nullptr)) {
                std::cerr << "Adaptive EKF Upgraded CUDA execution failed.\n";
                return 1;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = out_tracks[0].state.value[0];
        } else
#endif
        if (use_parallel) {
            backend = "CPU_PARALLEL";
            kf::common::Stopwatch sw;
            if (!kf::ekf::upgraded::upgraded_parallel_step(
                    in_tracks.data(), meas.data(), batch_size, params, out_tracks.data())) {
                std::cerr << "Adaptive EKF Upgraded CPU parallel execution failed.\n";
                return 1;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = out_tracks[0].state.value[0];
        } else {
            backend = "CPU_SEQUENTIAL";
            kf::common::Stopwatch sw;
            for (std::size_t i = 0; i < batch_size; ++i) {
                if (!kf::ekf::upgraded::upgraded_sequential_step(in_tracks[i], meas[i], params)) {
                    std::cerr << "Adaptive EKF Upgraded CPU sequential execution failed.\n";
                    return 1;
                }
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = in_tracks[0].state.value[0];
        }
    }

    std::cout << "[EKF Adaptive] variant=" << mode
              << " selected_backend=" << backend
              << " tracks=" << batch_size
              << " elapsed_ms=" << elapsed_ms
              << " track0_x=" << sample_x << '\n';
    return 0;
}
