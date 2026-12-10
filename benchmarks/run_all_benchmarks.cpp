#include "lkf/original/lkf_original.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"
#include "ekf/original/ekf_original.hpp"
#include "ekf/upgraded/ekf_upgraded.hpp"

#ifdef LKF_EKF_HAS_CUDA
#include "lkf/upgraded/lkf_upgraded_gpu.hpp"
#include "ekf/original/ekf_original_gpu.hpp"
#include "ekf/upgraded/ekf_upgraded_gpu.hpp"
#endif

#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

template <typename Fn>
double measure_ms(Fn&& fn, int iters = 5) {
    fn(); // warmup
    double total = 0.0;
    for (int i = 0; i < iters; ++i) {
        const auto t0 = Clock::now();
        fn();
        const auto t1 = Clock::now();
        total += std::chrono::duration<double, std::milli>(t1 - t0).count();
    }
    return total / static_cast<double>(iters);
}

void write_row(std::ofstream& csv, const std::string& filter, const std::string& backend,
               std::size_t n, double wall_ms, double kernel_ms) {
    const double throughput = (wall_ms > 0.0) ? (static_cast<double>(n) / (wall_ms * 1e-3)) : 0.0;
    csv << filter << "," << backend << "," << n << ","
        << std::fixed << std::setprecision(4) << wall_ms << ","
        << std::fixed << std::setprecision(4) << kernel_ms << ","
        << std::fixed << std::setprecision(1) << throughput << "\n";
    std::cout << std::left << std::setw(18) << filter
              << std::setw(18) << backend
              << "N=" << std::setw(8) << n
              << "wall=" << std::setw(10) << std::fixed << std::setprecision(3) << wall_ms << " ms"
              << "throughput=" << std::fixed << std::setprecision(0) << throughput << " tracks/s\n";
}

} // namespace

int main(int argc, char** argv) {
    const std::string out_path = (argc > 1)
        ? argv[1]
        : "benchmarks/results/processed/full_comparison_results.csv";

    std::ofstream csv(out_path);
    if (!csv) {
        std::cerr << "Failed to open output CSV: " << out_path << "\n";
        return 1;
    }
    csv << "filter_variant,backend,batch_size,wall_time_ms,gpu_kernel_ms,throughput_tracks_per_sec\n";

    constexpr double dt = 0.1;
    constexpr double sigma_a = 1.25;
    constexpr double q_var = sigma_a * sigma_a;
    const std::vector<std::size_t> batch_sizes = {100, 1000, 10000, 50000};

    for (std::size_t N : batch_sizes) {
        std::vector<kf::common::LkfState> lkf_s(N);
        std::vector<kf::common::LkfCovariance> lkf_c(N);
        std::vector<kf::common::LkfMeasurement> lkf_m(N);
        std::vector<kf::lkf::upgraded::Measurement> lkf_um(N);
        std::vector<kf::lkf::upgraded::Track> lkf_t(N);

        std::vector<kf::common::EkfTrack> ekf_t(N);
        std::vector<kf::common::EkfMeasurement> ekf_m(N);

        for (std::size_t i = 0; i < N; ++i) {
            const double f = static_cast<double>(i % 500 + 1);
            lkf_s[i].value = {100.0 + f, -50.0 + 0.5 * f, 40.0 + 0.2 * f, 12.0, -4.5, 1.5};
            lkf_c[i].A = {4.0, 0.2, 0.1, 0.2, 5.0, 0.15, 0.1, 0.15, 3.5};
            lkf_c[i].C = {0.5, 0.05, 0.0, 0.04, 0.6, 0.02, 0.0, 0.01, 0.4};
            lkf_c[i].D = {1.5, 0.1, 0.0, 0.1, 1.8, 0.05, 0.0, 0.05, 1.2};
            lkf_m[i].position = {lkf_s[i].value[0] + 1.5, lkf_s[i].value[1] - 0.6, lkf_s[i].value[2] + 0.3};
            lkf_m[i].R = {1.2, 0.08, 0.02, 0.08, 1.4, 0.04, 0.02, 0.04, 1.1};
            lkf_um[i].position = lkf_m[i].position;
            lkf_um[i].R = lkf_m[i].R;
            lkf_t[i].state.value = lkf_s[i].value;
            lkf_t[i].covariance.A = lkf_c[i].A;
            lkf_t[i].covariance.C = lkf_c[i].C;
            lkf_t[i].covariance.D = lkf_c[i].D;

            ekf_t[i].state.value = {120.0 + f, 80.0 - 0.5 * f, 45.0 + 0.3 * f, 10.0, -3.0, 1.2};
            ekf_t[i].covariance.A = lkf_c[i].A;
            ekf_t[i].covariance.C = lkf_c[i].C;
            ekf_t[i].covariance.D = lkf_c[i].D;
            const double px = ekf_t[i].state.value[0] + 1.0, py = ekf_t[i].state.value[1] - 0.3, pz = ekf_t[i].state.value[2] + 0.12;
            const double rxy = std::hypot(px, py), rng = std::hypot(rxy, pz);
            ekf_m[i].value = {rng + 0.3, std::atan2(py, px), std::atan2(pz, rxy)};
            ekf_m[i].R = {0.8, 0.0005, 0.0002, 0.0005, 0.0004, 0.0001, 0.0002, 0.0001, 0.0004};
            ekf_m[i].valid = true;
        }

        // 1. Original LKF CPU Sequential
        {
            std::vector<kf::common::LkfState> out_s(N);
            std::vector<kf::common::LkfCovariance> out_c(N);
            const double ms = measure_ms([&]() {
                for (std::size_t i = 0; i < N; ++i)
                    kf::lkf::original::original_lkf_step(lkf_s[i], lkf_c[i], lkf_m[i], dt, q_var, out_s[i], out_c[i]);
            });
            write_row(csv, "Original_LKF", "CPU_Sequential", N, ms, 0.0);
        }

        // 2. Upgraded LKF CPU Sequential & OpenMP Parallel
        {
            const kf::lkf::upgraded::Parameters p{dt, sigma_a};
            std::vector<kf::lkf::upgraded::Track> work = lkf_t;
            const double ms_seq = measure_ms([&]() {
                work = lkf_t;
                for (std::size_t i = 0; i < N; ++i)
                    kf::lkf::upgraded::upgraded_sequential_step(work[i], lkf_um[i], p);
            });
            write_row(csv, "Upgraded_LKF", "CPU_Sequential", N, ms_seq, 0.0);

            std::vector<kf::lkf::upgraded::Track> out_par(N);
            const double ms_par = measure_ms([&]() {
                kf::lkf::upgraded::upgraded_parallel_step(lkf_t.data(), lkf_um.data(), N, p, out_par.data());
            });
            write_row(csv, "Upgraded_LKF", "CPU_OpenMP", N, ms_par, 0.0);

#ifdef LKF_EKF_HAS_CUDA
            if (kf::lkf::upgraded::upgraded_cuda_available()) {
                std::vector<kf::lkf::upgraded::Track> out_gpu;
                double k_ms = 0.0;
                const double ms_gpu = measure_ms([&]() {
                    kf::lkf::upgraded::upgraded_batch_cuda(lkf_t, lkf_um, p, out_gpu, &k_ms);
                });
                write_row(csv, "Upgraded_LKF", "CUDA_GPU", N, ms_gpu, k_ms);
            }
#endif
        }

        // 3. Original EKF CPU Sequential & OpenMP Parallel
        {
            std::vector<kf::common::EkfTrack> work = ekf_t;
            const double ms_seq = measure_ms([&]() {
                work = ekf_t;
                for (std::size_t i = 0; i < N; ++i)
                    kf::ekf::original::original_sequential_step(work[i], ekf_m[i], dt, sigma_a);
            });
            write_row(csv, "Original_EKF", "CPU_Sequential", N, ms_seq, 0.0);

            std::vector<kf::common::EkfTrack> out_par(N);
            const double ms_par = measure_ms([&]() {
                kf::ekf::original::original_parallel_step(ekf_t.data(), ekf_m.data(), N, dt, sigma_a, out_par.data());
            });
            write_row(csv, "Original_EKF", "CPU_OpenMP", N, ms_par, 0.0);

#ifdef LKF_EKF_HAS_CUDA
            if (kf::ekf::upgraded::upgraded_cuda_available()) {
                std::vector<kf::common::EkfTrack> out_gpu(N);
                const kf::ekf::original::GpuBatchOptions opts{dt, sigma_a};
                const double ms_gpu = measure_ms([&]() {
                    kf::ekf::original::original_ekf_gpu_batch(ekf_t.data(), ekf_m.data(), out_gpu.data(), N, opts);
                });
                write_row(csv, "Original_EKF", "CUDA_GPU", N, ms_gpu, 0.0);
            }
#endif
        }

        // 4. Upgraded EKF CPU Sequential, OpenMP Parallel & CUDA GPU
        {
            const kf::ekf::upgraded::Parameters p{dt, sigma_a};
            std::vector<kf::common::EkfTrack> work = ekf_t;
            const double ms_seq = measure_ms([&]() {
                work = ekf_t;
                for (std::size_t i = 0; i < N; ++i)
                    kf::ekf::upgraded::upgraded_sequential_step(work[i], ekf_m[i], p);
            });
            write_row(csv, "Upgraded_EKF", "CPU_Sequential", N, ms_seq, 0.0);

            std::vector<kf::common::EkfTrack> out_par(N);
            const double ms_par = measure_ms([&]() {
                kf::ekf::upgraded::upgraded_parallel_step(ekf_t.data(), ekf_m.data(), N, p, out_par.data());
            });
            write_row(csv, "Upgraded_EKF", "CPU_OpenMP", N, ms_par, 0.0);

#ifdef LKF_EKF_HAS_CUDA
            if (kf::ekf::upgraded::upgraded_cuda_available()) {
                std::vector<kf::common::EkfTrack> out_gpu;
                double k_ms = 0.0;
                const double ms_gpu = measure_ms([&]() {
                    kf::ekf::upgraded::upgraded_batch_cuda(ekf_t, ekf_m, p, out_gpu, &k_ms);
                });
                write_row(csv, "Upgraded_EKF", "CUDA_GPU", N, ms_gpu, k_ms);
            }
#endif
        }
    }

    std::cout << "\nSaved benchmark results to: " << out_path << "\n";
    return 0;
}
