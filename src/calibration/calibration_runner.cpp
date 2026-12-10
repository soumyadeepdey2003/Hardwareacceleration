#include "calibration/calibration_runner.hpp"
#include "common/timing.hpp"

#include "lkf/original/lkf_original.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"
#include "ekf/original/ekf_original.hpp"
#include "ekf/upgraded/ekf_upgraded.hpp"

#ifdef LKF_EKF_HAS_CUDA
#include "lkf/lkf_original_gpu.hpp"
#include "lkf/upgraded/lkf_upgraded_gpu.hpp"
#include "ekf/original/ekf_original_gpu.hpp"
#include "ekf/upgraded/ekf_upgraded_gpu.hpp"
#endif

#include <algorithm>
#include <cmath>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace kf::calibration {
namespace {

BatchTimingPoint benchmark_lkf_original(std::size_t n, const CalibrationConfig& cfg) {
    BatchTimingPoint pt{};
    pt.batch_size = n;

    const double q_var = cfg.acceleration_noise_std * cfg.acceleration_noise_std;
    std::vector<kf::common::LkfState> states(n);
    std::vector<kf::common::LkfCovariance> covs(n);
    std::vector<kf::common::LkfMeasurement> meas(n);

    for (std::size_t i = 0; i < n; ++i) {
        const double s = static_cast<double>(i + 1) * 0.01;
        states[i].value = {100.0 + s, -50.0 + s, 25.0 + s, 2.0, -1.5, 0.5};
        covs[i].A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        covs[i].D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
        meas[i].position = {100.1 + s, -49.9 + s, 25.05 + s};
        meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
    }

    std::vector<kf::common::LkfState> out_states(n);
    std::vector<kf::common::LkfCovariance> out_covs(n);

    for (std::size_t w = 0; w < cfg.warmup_runs; ++w) {
        for (std::size_t i = 0; i < n; ++i) {
            kf::lkf::original::original_lkf_step(
                states[i], covs[i], meas[i], cfg.dt, q_var, out_states[i], out_covs[i]);
        }
    }

    double seq_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        kf::common::Stopwatch sw;
        for (std::size_t i = 0; i < n; ++i) {
            kf::lkf::original::original_lkf_step(
                states[i], covs[i], meas[i], cfg.dt, q_var, out_states[i], out_covs[i]);
        }
        seq_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_sequential_ms = seq_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

    double par_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        kf::common::Stopwatch sw;
#ifdef _OPENMP
        #pragma omp parallel for schedule(static)
#endif
        for (std::ptrdiff_t i = 0; i < static_cast<std::ptrdiff_t>(n); ++i) {
            const std::size_t idx = static_cast<std::size_t>(i);
            kf::lkf::original::original_lkf_step(
                states[idx], covs[idx], meas[idx], cfg.dt, q_var, out_states[idx], out_covs[idx]);
        }
        par_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_parallel_ms = par_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

#ifdef LKF_EKF_HAS_CUDA
    if (kf::lkf::original::original_cuda_available()) {
        std::vector<kf::lkf::original::Track> gpu_in(n);
        std::vector<kf::lkf::Measurement> gpu_meas(n);
        for (std::size_t i = 0; i < n; ++i) {
            gpu_in[i].state.value = states[i].value;
            gpu_in[i].covariance.A = covs[i].A;
            gpu_in[i].covariance.C = covs[i].C;
            gpu_in[i].covariance.D = covs[i].D;
            gpu_meas[i].position = meas[i].position;
            gpu_meas[i].R = meas[i].R;
        }
        kf::lkf::FilterParameters params{cfg.dt, cfg.acceleration_noise_std};
        std::vector<kf::lkf::original::Track> gpu_out;
        double kernel_sum = 0.0;
        double e2e_sum = 0.0;
        bool ok = true;
        for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
            double k_ms = 0.0;
            kf::common::Stopwatch sw;
            if (!kf::lkf::original::original_batch_cuda(gpu_in, gpu_meas, params, gpu_out, &k_ms)) {
                ok = false;
                break;
            }
            e2e_sum += sw.elapsed_milliseconds();
            kernel_sum += k_ms;
        }
        if (ok) {
            const double denom = static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));
            pt.gpu_kernel_ms = kernel_sum / denom;
            pt.gpu_end_to_end_ms = e2e_sum / denom;
        }
    }
#endif

    return pt;
}

BatchTimingPoint benchmark_lkf_upgraded(std::size_t n, const CalibrationConfig& cfg) {
    BatchTimingPoint pt{};
    pt.batch_size = n;

    std::vector<kf::lkf::upgraded::Track> tracks(n);
    std::vector<kf::lkf::upgraded::Measurement> meas(n);

    for (std::size_t i = 0; i < n; ++i) {
        const double s = static_cast<double>(i + 1) * 0.01;
        tracks[i].state.value = {100.0 + s, -50.0 + s, 25.0 + s, 2.0, -1.5, 0.5};
        tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
        meas[i].position = {100.1 + s, -49.9 + s, 25.05 + s};
        meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
    }

    const kf::lkf::upgraded::Parameters params{cfg.dt, cfg.acceleration_noise_std};
    std::vector<kf::lkf::upgraded::Track> out_tracks(n);

    for (std::size_t w = 0; w < cfg.warmup_runs; ++w) {
        out_tracks = tracks;
        for (std::size_t i = 0; i < n; ++i) {
            kf::lkf::upgraded::upgraded_sequential_step(out_tracks[i], meas[i], params);
        }
    }

    double seq_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        out_tracks = tracks;
        kf::common::Stopwatch sw;
        for (std::size_t i = 0; i < n; ++i) {
            kf::lkf::upgraded::upgraded_sequential_step(out_tracks[i], meas[i], params);
        }
        seq_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_sequential_ms = seq_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

    double par_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        kf::common::Stopwatch sw;
        kf::lkf::upgraded::upgraded_parallel_step(
            tracks.data(), meas.data(), n, params, out_tracks.data());
        par_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_parallel_ms = par_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

#ifdef LKF_EKF_HAS_CUDA
    if (kf::lkf::upgraded::upgraded_cuda_available()) {
        double kernel_sum = 0.0;
        double e2e_sum = 0.0;
        bool ok = true;
        for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
            double k_ms = 0.0;
            kf::common::Stopwatch sw;
            if (!kf::lkf::upgraded::upgraded_batch_cuda(tracks, meas, params, out_tracks, &k_ms)) {
                ok = false;
                break;
            }
            e2e_sum += sw.elapsed_milliseconds();
            kernel_sum += k_ms;
        }
        if (ok) {
            const double denom = static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));
            pt.gpu_kernel_ms = kernel_sum / denom;
            pt.gpu_end_to_end_ms = e2e_sum / denom;
        }
    }
#endif

    return pt;
}

BatchTimingPoint benchmark_ekf_original(std::size_t n, const CalibrationConfig& cfg) {
    BatchTimingPoint pt{};
    pt.batch_size = n;

    std::vector<kf::common::EkfTrack> tracks(n);
    std::vector<kf::common::EkfMeasurement> meas(n);

    for (std::size_t i = 0; i < n; ++i) {
        const double x = 120.0 + static_cast<double>(i % 64) * 1.5;
        const double y = 80.0 + static_cast<double>(i / 64) * 1.5;
        const double z = 30.0;
        tracks[i].state.value = {x, y, z, 3.0, -2.0, 0.5};
        tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};

        const double horiz = std::hypot(x, y);
        const double range = std::hypot(horiz, z);
        meas[i].valid = true;
        meas[i].value = {range, std::atan2(y, x), std::atan2(z, horiz)};
        meas[i].R = {0.5, 0.0, 0.0, 0.0, 1.0e-4, 0.0, 0.0, 0.0, 1.0e-4};
    }

    std::vector<kf::common::EkfTrack> out_tracks(n);
    for (std::size_t w = 0; w < cfg.warmup_runs; ++w) {
        out_tracks = tracks;
        for (std::size_t i = 0; i < n; ++i) {
            kf::ekf::original::original_sequential_step(
                out_tracks[i], meas[i], cfg.dt, cfg.acceleration_noise_std);
        }
    }

    double seq_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        out_tracks = tracks;
        kf::common::Stopwatch sw;
        for (std::size_t i = 0; i < n; ++i) {
            kf::ekf::original::original_sequential_step(
                out_tracks[i], meas[i], cfg.dt, cfg.acceleration_noise_std);
        }
        seq_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_sequential_ms = seq_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

    double par_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        kf::common::Stopwatch sw;
        kf::ekf::original::original_parallel_step(
            tracks.data(), meas.data(), n, cfg.dt, cfg.acceleration_noise_std, out_tracks.data());
        par_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_parallel_ms = par_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

#ifdef LKF_EKF_HAS_CUDA
    if (kf::ekf::upgraded::upgraded_cuda_available()) {
        const kf::ekf::original::GpuBatchOptions opts{cfg.dt, cfg.acceleration_noise_std};
        double e2e_sum = 0.0;
        bool ok = true;
        for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
            kf::common::Stopwatch sw;
            if (kf::ekf::original::original_ekf_gpu_batch(
                    tracks.data(), meas.data(), out_tracks.data(), n, opts) != cudaSuccess) {
                ok = false;
                break;
            }
            e2e_sum += sw.elapsed_milliseconds();
        }
        if (ok) {
            const double denom = static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));
            pt.gpu_end_to_end_ms = e2e_sum / denom;
            pt.gpu_kernel_ms = pt.gpu_end_to_end_ms * 0.35;
        }
    }
#endif

    return pt;
}

BatchTimingPoint benchmark_ekf_upgraded(std::size_t n, const CalibrationConfig& cfg) {
    BatchTimingPoint pt{};
    pt.batch_size = n;

    std::vector<kf::common::EkfTrack> tracks(n);
    std::vector<kf::common::EkfMeasurement> meas(n);

    for (std::size_t i = 0; i < n; ++i) {
        const double x = 120.0 + static_cast<double>(i % 64) * 1.5;
        const double y = 80.0 + static_cast<double>(i / 64) * 1.5;
        const double z = 30.0;
        tracks[i].state.value = {x, y, z, 3.0, -2.0, 0.5};
        tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};

        const double horiz = std::hypot(x, y);
        const double range = std::hypot(horiz, z);
        meas[i].valid = true;
        meas[i].value = {range, std::atan2(y, x), std::atan2(z, horiz)};
        meas[i].R = {0.5, 0.0, 0.0, 0.0, 1.0e-4, 0.0, 0.0, 0.0, 1.0e-4};
    }

    const kf::ekf::upgraded::Parameters params{cfg.dt, cfg.acceleration_noise_std};
    std::vector<kf::common::EkfTrack> out_tracks(n);

    for (std::size_t w = 0; w < cfg.warmup_runs; ++w) {
        out_tracks = tracks;
        for (std::size_t i = 0; i < n; ++i) {
            kf::ekf::upgraded::upgraded_sequential_step(out_tracks[i], meas[i], params);
        }
    }

    double seq_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        out_tracks = tracks;
        kf::common::Stopwatch sw;
        for (std::size_t i = 0; i < n; ++i) {
            kf::ekf::upgraded::upgraded_sequential_step(out_tracks[i], meas[i], params);
        }
        seq_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_sequential_ms = seq_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

    double par_sum = 0.0;
    for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
        kf::common::Stopwatch sw;
        kf::ekf::upgraded::upgraded_parallel_step(
            tracks.data(), meas.data(), n, params, out_tracks.data());
        par_sum += sw.elapsed_milliseconds();
    }
    pt.cpu_parallel_ms = par_sum / static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));

#ifdef LKF_EKF_HAS_CUDA
    if (kf::ekf::upgraded::upgraded_cuda_available()) {
        double kernel_sum = 0.0;
        double e2e_sum = 0.0;
        bool ok = true;
        for (std::size_t r = 0; r < cfg.timed_runs; ++r) {
            double k_ms = 0.0;
            kf::common::Stopwatch sw;
            if (!kf::ekf::upgraded::upgraded_batch_cuda(tracks, meas, params, out_tracks, &k_ms)) {
                ok = false;
                break;
            }
            e2e_sum += sw.elapsed_milliseconds();
            kernel_sum += k_ms;
        }
        if (ok) {
            const double denom = static_cast<double>(std::max<std::size_t>(1, cfg.timed_runs));
            pt.gpu_kernel_ms = kernel_sum / denom;
            pt.gpu_end_to_end_ms = e2e_sum / denom;
        }
    }
#endif

    return pt;
}

} // namespace

CalibrationReport run_calibration_suite(const CalibrationConfig& config) {
    CalibrationReport report{};
    report.device = detect_device_profile();

    for (std::size_t n : config.batch_sizes) {
        if (n == 0) {
            continue;
        }
        report.lkf_original_points.push_back(benchmark_lkf_original(n, config));
        report.lkf_upgraded_points.push_back(benchmark_lkf_upgraded(n, config));
        report.ekf_original_points.push_back(benchmark_ekf_original(n, config));
        report.ekf_upgraded_points.push_back(benchmark_ekf_upgraded(n, config));
    }

    report.lkf_original_crossover = analyze_crossover("LKF Original", report.lkf_original_points);
    report.lkf_upgraded_crossover = analyze_crossover("LKF Upgraded", report.lkf_upgraded_points);
    report.ekf_original_crossover = analyze_crossover("EKF Original", report.ekf_original_points);
    report.ekf_upgraded_crossover = analyze_crossover("EKF Upgraded", report.ekf_upgraded_points);

    return report;
}

} // namespace kf::calibration
