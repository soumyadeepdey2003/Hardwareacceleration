#include "calibration/calibration_runner.hpp"
#include "common/timing.hpp"
#include "lkf/original/lkf_original.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"

#ifdef LKF_EKF_HAS_CUDA
#include "lkf/lkf_original_gpu.hpp"
#include "lkf/upgraded/lkf_upgraded_gpu.hpp"
#endif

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
        ? report.lkf_original_crossover
        : report.lkf_upgraded_crossover;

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
        const double q_var = accel_std * accel_std;

        std::vector<kf::common::LkfState> states(batch_size);
        std::vector<kf::common::LkfCovariance> covs(batch_size);
        std::vector<kf::common::LkfMeasurement> meas(batch_size);
        for (std::size_t i = 0; i < batch_size; ++i) {
            const double offset = static_cast<double>(i) * 0.05;
            states[i].value = {100.0 + offset, -40.0 + offset, 20.0 + offset, 2.5, -1.0, 0.25};
            covs[i].A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
            covs[i].D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
            meas[i].position = {100.12 + offset, -40.05 + offset, 20.01 + offset};
            meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
        }

#ifdef LKF_EKF_HAS_CUDA
        if (use_gpu && kf::lkf::original::original_cuda_available()) {
            backend = "CUDA_GPU";
            std::vector<kf::lkf::original::Track> gpu_in(batch_size);
            std::vector<kf::lkf::Measurement> gpu_m(batch_size);
            for (std::size_t i = 0; i < batch_size; ++i) {
                gpu_in[i].state.value = states[i].value;
                gpu_in[i].covariance.A = covs[i].A;
                gpu_in[i].covariance.C = covs[i].C;
                gpu_in[i].covariance.D = covs[i].D;
                gpu_m[i].position = meas[i].position;
                gpu_m[i].R = meas[i].R;
            }
            kf::lkf::FilterParameters fp{dt, accel_std};
            std::vector<kf::lkf::original::Track> out_tracks;
            kf::common::Stopwatch sw;
            if (!kf::lkf::original::original_batch_cuda(gpu_in, gpu_m, fp, out_tracks, nullptr)) {
                std::cerr << "Adaptive LKF Original CUDA execution failed.\n";
                return 1;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = out_tracks[0].state.value[0];
        } else
#endif
        {
            backend = use_parallel ? "CPU_PARALLEL" : "CPU_SEQUENTIAL";
            kf::common::Stopwatch sw;
            for (std::size_t i = 0; i < batch_size; ++i) {
                kf::common::LkfState next_s{};
                kf::common::LkfCovariance next_c{};
                if (!kf::lkf::original::original_lkf_step(
                        states[i], covs[i], meas[i], dt, q_var, next_s, next_c)) {
                    std::cerr << "Adaptive LKF Original CPU execution failed.\n";
                    return 1;
                }
                states[i] = next_s;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = states[0].value[0];
        }
    } else {
        const kf::lkf::upgraded::Parameters params{0.05, 0.5};
        std::vector<kf::lkf::upgraded::Track> in_tracks(batch_size);
        std::vector<kf::lkf::upgraded::Track> out_tracks(batch_size);
        std::vector<kf::lkf::upgraded::Measurement> meas(batch_size);

        for (std::size_t i = 0; i < batch_size; ++i) {
            const double offset = static_cast<double>(i) * 0.05;
            in_tracks[i].state.value = {100.0 + offset, -40.0 + offset, 20.0 + offset, 2.5, -1.0, 0.25};
            in_tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
            in_tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
            meas[i].position = {100.12 + offset, -40.05 + offset, 20.01 + offset};
            meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
        }

#ifdef LKF_EKF_HAS_CUDA
        if (use_gpu && kf::lkf::upgraded::upgraded_cuda_available()) {
            backend = "CUDA_GPU";
            kf::common::Stopwatch sw;
            if (!kf::lkf::upgraded::upgraded_batch_cuda(in_tracks, meas, params, out_tracks, nullptr)) {
                std::cerr << "Adaptive LKF Upgraded CUDA execution failed.\n";
                return 1;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = out_tracks[0].state.value[0];
        } else
#endif
        if (use_parallel) {
            backend = "CPU_PARALLEL";
            kf::common::Stopwatch sw;
            if (!kf::lkf::upgraded::upgraded_parallel_step(
                    in_tracks.data(), meas.data(), batch_size, params, out_tracks.data())) {
                std::cerr << "Adaptive LKF Upgraded CPU parallel execution failed.\n";
                return 1;
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = out_tracks[0].state.value[0];
        } else {
            backend = "CPU_SEQUENTIAL";
            kf::common::Stopwatch sw;
            for (std::size_t i = 0; i < batch_size; ++i) {
                if (!kf::lkf::upgraded::upgraded_sequential_step(in_tracks[i], meas[i], params)) {
                    std::cerr << "Adaptive LKF Upgraded CPU sequential execution failed.\n";
                    return 1;
                }
            }
            elapsed_ms = sw.elapsed_milliseconds();
            sample_x = in_tracks[0].state.value[0];
        }
    }

    std::cout << "[LKF Adaptive] variant=" << mode
              << " selected_backend=" << backend
              << " tracks=" << batch_size
              << " elapsed_ms=" << elapsed_ms
              << " track0_x=" << sample_x << '\n';
    return 0;
}
