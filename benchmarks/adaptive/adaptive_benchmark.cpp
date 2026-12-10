#include "calibration/calibration_runner.hpp"
#include "common/timing.hpp"
#include "ekf/upgraded/ekf_upgraded.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"

#ifdef LKF_EKF_HAS_CUDA
#include "ekf/upgraded/ekf_upgraded_gpu.hpp"
#include "lkf/upgraded/lkf_upgraded_gpu.hpp"
#endif

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main() {
    kf::calibration::CalibrationConfig cfg{};
    cfg.batch_sizes = {64, 256, 1024, 4096, 16384, 65536};
    cfg.warmup_runs = 1;
    cfg.timed_runs = 3;

    const auto report = kf::calibration::run_calibration_suite(cfg);

    std::cout << "[Adaptive Scheduler Benchmark]\n";
    std::cout << "LKF Upgraded Crossovers: CPU_Par=" << report.lkf_upgraded_crossover.cpu_parallel_crossover_batch
              << " GPU_E2E=" << report.lkf_upgraded_crossover.gpu_end_to_end_crossover_batch << '\n';
    std::cout << "EKF Upgraded Crossovers: CPU_Par=" << report.ekf_upgraded_crossover.cpu_parallel_crossover_batch
              << " GPU_E2E=" << report.ekf_upgraded_crossover.gpu_end_to_end_crossover_batch << "\n\n";

    std::cout << std::left
              << std::setw(10) << "Batch"
              << std::setw(18) << "LKF_Backend"
              << std::setw(16) << "LKF_Time(ms)"
              << std::setw(18) << "EKF_Backend"
              << std::setw(16) << "EKF_Time(ms)" << '\n';

    std::cout << std::fixed << std::setprecision(4);
    for (std::size_t n : cfg.batch_sizes) {
        std::string lkf_backend = "CPU_SEQUENTIAL";
        double lkf_ms = 0.0;
        {
            const kf::lkf::upgraded::Parameters p{0.05, 0.5};
            std::vector<kf::lkf::upgraded::Track> in_t(n), out_t(n);
            std::vector<kf::lkf::upgraded::Measurement> m(n);
            for (std::size_t i = 0; i < n; ++i) {
                in_t[i].state.value = {100.0 + i * 0.01, -40.0, 20.0, 2.0, -1.0, 0.2};
                in_t[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
                in_t[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
                m[i].position = {100.1 + i * 0.01, -40.05, 20.01};
                m[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
            }

            const bool use_gpu = report.device.cuda_available &&
                report.lkf_upgraded_crossover.gpu_end_to_end_crossover_batch > 0 &&
                n >= report.lkf_upgraded_crossover.gpu_end_to_end_crossover_batch;
            const bool use_par = !use_gpu &&
                report.lkf_upgraded_crossover.cpu_parallel_crossover_batch > 0 &&
                n >= report.lkf_upgraded_crossover.cpu_parallel_crossover_batch;

            kf::common::Stopwatch sw;
#ifdef LKF_EKF_HAS_CUDA
            if (use_gpu && kf::lkf::upgraded::upgraded_cuda_available()) {
                lkf_backend = "CUDA_GPU";
                kf::lkf::upgraded::upgraded_batch_cuda(in_t, m, p, out_t, nullptr);
            } else
#endif
            if (use_par) {
                lkf_backend = "CPU_PARALLEL";
                kf::lkf::upgraded::upgraded_parallel_step(in_t.data(), m.data(), n, p, out_t.data());
            } else {
                for (std::size_t i = 0; i < n; ++i) {
                    kf::lkf::upgraded::upgraded_sequential_step(in_t[i], m[i], p);
                }
            }
            lkf_ms = sw.elapsed_milliseconds();
        }

        std::string ekf_backend = "CPU_SEQUENTIAL";
        double ekf_ms = 0.0;
        {
            const kf::ekf::upgraded::Parameters p{0.05, 0.5};
            std::vector<kf::common::EkfTrack> in_t(n), out_t(n);
            std::vector<kf::common::EkfMeasurement> m(n);
            for (std::size_t i = 0; i < n; ++i) {
                const double x = 120.0 + (i % 64) * 1.5;
                const double y = 80.0 + (i / 64) * 1.5;
                const double z = 30.0;
                in_t[i].state.value = {x, y, z, 3.0, -2.0, 0.5};
                in_t[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
                in_t[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
                const double h = std::hypot(x, y);
                m[i].valid = true;
                m[i].value = {std::hypot(h, z), std::atan2(y, x), std::atan2(z, h)};
                m[i].R = {0.5, 0.0, 0.0, 0.0, 1.0e-4, 0.0, 0.0, 0.0, 1.0e-4};
            }

            const bool use_gpu = report.device.cuda_available &&
                report.ekf_upgraded_crossover.gpu_end_to_end_crossover_batch > 0 &&
                n >= report.ekf_upgraded_crossover.gpu_end_to_end_crossover_batch;
            const bool use_par = !use_gpu &&
                report.ekf_upgraded_crossover.cpu_parallel_crossover_batch > 0 &&
                n >= report.ekf_upgraded_crossover.cpu_parallel_crossover_batch;

            kf::common::Stopwatch sw;
#ifdef LKF_EKF_HAS_CUDA
            if (use_gpu && kf::ekf::upgraded::upgraded_cuda_available()) {
                ekf_backend = "CUDA_GPU";
                kf::ekf::upgraded::upgraded_batch_cuda(in_t, m, p, out_t, nullptr);
            } else
#endif
            if (use_par) {
                ekf_backend = "CPU_PARALLEL";
                kf::ekf::upgraded::upgraded_parallel_step(in_t.data(), m.data(), n, p, out_t.data());
            } else {
                for (std::size_t i = 0; i < n; ++i) {
                    kf::ekf::upgraded::upgraded_sequential_step(in_t[i], m[i], p);
                }
            }
            ekf_ms = sw.elapsed_milliseconds();
        }

        std::cout << std::left
                  << std::setw(10) << n
                  << std::setw(18) << lkf_backend
                  << std::setw(16) << lkf_ms
                  << std::setw(18) << ekf_backend
                  << std::setw(16) << ekf_ms << '\n';
    }
    return 0;
}
