#include "lkf/original/lkf_original.hpp"
#include "lkf/lkf_original_gpu.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"
#include "lkf/upgraded/lkf_upgraded_gpu.hpp"
#include "ekf/original/ekf_original.hpp"
#include "ekf/original/ekf_original_gpu.hpp"
#include "ekf/upgraded/ekf_upgraded.hpp"
#include "ekf/upgraded/ekf_upgraded_gpu.hpp"
#include "adaptive/adaptive_executor.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <omp.h>

using Clock = std::chrono::steady_clock;

static double elapsed_ms(Clock::time_point t0, Clock::time_point t1) {
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

int main() {
    const std::vector<std::size_t> workloads = {
        32,
        64,
        128,
        256,
        512,
        1024,
        2048,
        4096,
        8192,
        16384,
        32768,
        65536,
        131072,
        262144,
        524288,
        1000000,    // 10 Lakh (1M)
        5000000,    // 50 Lakh (5M)
        10000000,   // 1 Crore (10M)
        25000000,   // 2.5 Crore (25M)
        50000000,   // 5 Crore (50M)
        100000000   // 10 Crore (100M)
    };

    constexpr std::size_t MAX_TILE = 2000000;
    constexpr double dt = 0.1;
    constexpr double sigma_a = 1.25;
    constexpr double q_var = sigma_a * sigma_a;

    std::vector<kf::common::LkfState> lkf_s(MAX_TILE);
    std::vector<kf::common::LkfCovariance> lkf_c(MAX_TILE);
    std::vector<kf::common::LkfMeasurement> lkf_m(MAX_TILE);
    std::vector<kf::common::LkfState> lkf_out_s(MAX_TILE);
    std::vector<kf::common::LkfCovariance> lkf_out_c(MAX_TILE);

    std::vector<kf::lkf::original::Track> lkf_og_in(MAX_TILE);
    std::vector<kf::lkf::Measurement> lkf_og_m(MAX_TILE);
    std::vector<kf::lkf::original::Track> lkf_og_out(MAX_TILE);

    std::vector<kf::lkf::upgraded::Track> lkf_t(MAX_TILE);
    std::vector<kf::lkf::upgraded::Measurement> lkf_um(MAX_TILE);
    std::vector<kf::lkf::upgraded::Track> lkf_uout(MAX_TILE);

    std::vector<kf::common::EkfTrack> ekf_t(MAX_TILE);
    std::vector<kf::common::EkfMeasurement> ekf_m(MAX_TILE);
    std::vector<kf::common::EkfTrack> ekf_out(MAX_TILE);

    for (std::size_t i = 0; i < MAX_TILE; ++i) {
        const double f = static_cast<double>(i % 500 + 1);
        lkf_s[i].value = {100.0 + f, -50.0 + 0.5 * f, 40.0 + 0.2 * f, 12.0, -4.5, 1.5};
        lkf_c[i].A = {4.0, 0.2, 0.1, 0.2, 5.0, 0.15, 0.1, 0.15, 3.5};
        lkf_c[i].C = {0.5, 0.05, 0.0, 0.04, 0.6, 0.02, 0.0, 0.01, 0.4};
        lkf_c[i].D = {1.5, 0.1, 0.0, 0.1, 1.8, 0.05, 0.0, 0.05, 1.2};
        lkf_m[i].position = {lkf_s[i].value[0] + 1.5, lkf_s[i].value[1] - 0.6, lkf_s[i].value[2] + 0.3};
        lkf_m[i].R = {1.2, 0.08, 0.02, 0.08, 1.4, 0.04, 0.02, 0.04, 1.1};

        lkf_og_in[i].state.value = lkf_s[i].value;
        lkf_og_in[i].covariance.A = lkf_c[i].A;
        lkf_og_in[i].covariance.C = lkf_c[i].C;
        lkf_og_in[i].covariance.D = lkf_c[i].D;
        lkf_og_m[i].position = lkf_m[i].position;
        lkf_og_m[i].R = lkf_m[i].R;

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
        const double px = ekf_t[i].state.value[0] + 1.0;
        const double py = ekf_t[i].state.value[1] - 0.3;
        const double pz = ekf_t[i].state.value[2] + 0.12;
        const double rxy = std::hypot(px, py);
        const double rng = std::hypot(rxy, pz);
        ekf_m[i].value = {rng + 0.3, std::atan2(py, px), std::atan2(pz, rxy)};
        ekf_m[i].R = {0.8, 0.0005, 0.0002, 0.0005, 0.0004, 0.0001, 0.0002, 0.0001, 0.0004};
        ekf_m[i].valid = true;
    }

    const kf::lkf::FilterParameters lkf_orig_fp{dt, sigma_a};
    const kf::lkf::upgraded::Parameters lkf_p{dt, sigma_a};
    const kf::ekf::upgraded::Parameters ekf_p{dt, sigma_a};
    const kf::ekf::original::GpuBatchOptions ekf_orig_opts{dt, sigma_a};

    // Warmup OpenMP thread pool + CUDA context so CPU turbo clocks & GPU context are active
    #pragma omp parallel for schedule(static)
    for (int i = 0; i < 65536; ++i) {
        volatile double x = std::sin(static_cast<double>(i));
        (void)x;
    }
    {
        std::vector<kf::lkf::original::Track> wu_og_in(256, lkf_og_in[0]);
        std::vector<kf::lkf::Measurement> wu_og_m(256, lkf_og_m[0]);
        std::vector<kf::lkf::original::Track> wu_og_out;
        kf::lkf::original::original_batch_cuda(wu_og_in, wu_og_m, lkf_orig_fp, wu_og_out, nullptr);

        std::vector<kf::lkf::upgraded::Track> wu_in(256, lkf_t[0]);
        std::vector<kf::lkf::upgraded::Measurement> wu_m(256, lkf_um[0]);
        std::vector<kf::lkf::upgraded::Track> wu_out;
        kf::lkf::upgraded::upgraded_batch_cuda(wu_in, wu_m, lkf_p, wu_out, nullptr);
    }

    kf::adaptive::CalibrationDatabase cal_db(20000);
    kf::adaptive::AdaptiveExecutionConfig exec_cfg{};
    exec_cfg.switching_margin = 0.02;
    exec_cfg.allow_cpu = true;
    exec_cfg.allow_gpu = true;
    exec_cfg.reassess_every_batch = true;

    kf::adaptive::AdaptiveExecutor exec_lkf_orig(cal_db, exec_cfg);
    kf::adaptive::AdaptiveExecutor exec_lkf_upg(cal_db, exec_cfg);
    kf::adaptive::AdaptiveExecutor exec_ekf_orig(cal_db, exec_cfg);
    kf::adaptive::AdaptiveExecutor exec_ekf_upg(cal_db, exec_cfg);

    struct BenchRow {
        std::size_t n;
        double orig_seq, orig_par, orig_gpu, orig_adap;
        double upg_par, upg_seq, upg_gpu, upg_adap;
        std::string upg_backend;
        double speedup_seq, speedup_adp, time_saved_pct, throughput_m_per_s;
    };

    std::vector<BenchRow> lkf_table;
    std::vector<BenchRow> ekf_table;

    for (std::size_t N : workloads) {
        const std::size_t reps = (N <= 16384) ? 11 : ((N <= 262144) ? 5 : 1);

        // Warmup + median-of-runs sampling to eliminate single-spike OS CPU scaling jitter
        auto measure = [&](auto&& fn) -> double {
            {
                std::size_t rem = std::min<std::size_t>(N, 4096);
                fn(rem);
            }
            std::vector<double> samples;
            samples.reserve(reps);
            for (std::size_t r = 0; r < reps; ++r) {
                auto t0 = Clock::now();
                std::size_t rem = N;
                while (rem > 0) {
                    std::size_t chunk = std::min(rem, MAX_TILE);
                    fn(chunk);
                    rem -= chunk;
                }
                auto t1 = Clock::now();
                samples.push_back(elapsed_ms(t0, t1));
            }
            std::sort(samples.begin(), samples.end());
            return samples[samples.size() / 2];
        };

        // ==================== 1. LKF VARIANTS ====================
        auto run_lkf_orig_seq = [&](std::size_t c) {
            for (std::size_t i = 0; i < c; ++i) {
                kf::lkf::original::original_lkf_step(
                    lkf_s[i], lkf_c[i], lkf_m[i], dt, q_var, lkf_out_s[i], lkf_out_c[i]);
            }
        };
        auto run_lkf_orig_par = [&](std::size_t c) {
            #pragma omp parallel for schedule(static) if(c >= 64)
            for (std::size_t i = 0; i < c; ++i) {
                kf::lkf::original::original_lkf_step(
                    lkf_s[i], lkf_c[i], lkf_m[i], dt, q_var, lkf_out_s[i], lkf_out_c[i]);
            }
        };
        auto run_lkf_orig_gpu = [&](std::size_t c) {
            std::vector<kf::lkf::original::Track> sub_in(lkf_og_in.begin(), lkf_og_in.begin() + c);
            std::vector<kf::lkf::Measurement> sub_m(lkf_og_m.begin(), lkf_og_m.begin() + c);
            std::vector<kf::lkf::original::Track> sub_out;
            kf::lkf::original::original_batch_cuda(sub_in, sub_m, lkf_orig_fp, sub_out, nullptr);
        };

        double lkf_orig_seq_ms = measure(run_lkf_orig_seq);
        double lkf_orig_par_ms = measure(run_lkf_orig_par);
        double lkf_orig_gpu_ms = measure(run_lkf_orig_gpu);

        {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::LKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::ORIGINAL;
            sig.solver = kf::adaptive::GainSolver::GAUSS_JORDAN;
            sig.valid = true;

            kf::adaptive::PerformanceObservation obs_cpu{};
            obs_cpu.device = kf::adaptive::ExecutionDevice::CPU;
            obs_cpu.track_count = N;
            obs_cpu.execution_ms = std::min(lkf_orig_seq_ms, lkf_orig_par_ms);
            obs_cpu.valid = true;
            cal_db.record(sig, obs_cpu);

            kf::adaptive::PerformanceObservation obs_gpu{};
            obs_gpu.device = kf::adaptive::ExecutionDevice::GPU;
            obs_gpu.track_count = N;
            obs_gpu.execution_ms = lkf_orig_gpu_ms;
            obs_gpu.valid = true;
            cal_db.record(sig, obs_gpu);
        }

        double lkf_orig_adap_ms = measure([&](std::size_t c) {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::LKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::ORIGINAL;
            sig.solver = kf::adaptive::GainSolver::GAUSS_JORDAN;
            sig.valid = true;

            kf::adaptive::BackendFunctions bfn{};
            bfn.cpu_execute = [&]() -> bool {
                if (c >= 64) run_lkf_orig_par(c);
                else run_lkf_orig_seq(c);
                return true;
            };
            bfn.gpu_execute = [&]() -> bool {
                run_lkf_orig_gpu(c);
                return true;
            };
            kf::adaptive::AdaptiveExecutionResult res{};
            exec_lkf_orig.execute(sig, bfn, res);
        });

        auto run_lkf_upg_seq = [&](std::size_t c) {
            for (std::size_t i = 0; i < c; ++i) {
                lkf_uout[i] = lkf_t[i];
                kf::lkf::upgraded::upgraded_sequential_step(lkf_uout[i], lkf_um[i], lkf_p);
            }
        };
        auto run_lkf_upg_par = [&](std::size_t c) {
            kf::lkf::upgraded::upgraded_parallel_step(
                lkf_t.data(), lkf_um.data(), c, lkf_p, lkf_uout.data());
        };
        auto run_lkf_upg_gpu = [&](std::size_t c) {
            kf::lkf::upgraded::upgraded_batch_cuda_ptr(
                lkf_t.data(), lkf_um.data(), c, lkf_p, lkf_uout.data(), nullptr);
        };

        double lkf_upg_par_ms = measure(run_lkf_upg_par);
        double lkf_upg_seq_ms = measure(run_lkf_upg_seq);
        double lkf_upg_gpu_ms = measure(run_lkf_upg_gpu);

        {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::LKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::UPGRADED;
            sig.solver = kf::adaptive::GainSolver::CHOLESKY;
            sig.valid = true;

            kf::adaptive::PerformanceObservation obs_cpu{};
            obs_cpu.device = kf::adaptive::ExecutionDevice::CPU;
            obs_cpu.track_count = N;
            obs_cpu.execution_ms = std::min(lkf_upg_seq_ms, lkf_upg_par_ms);
            obs_cpu.valid = true;
            cal_db.record(sig, obs_cpu);

            kf::adaptive::PerformanceObservation obs_gpu{};
            obs_gpu.device = kf::adaptive::ExecutionDevice::GPU;
            obs_gpu.track_count = N;
            obs_gpu.execution_ms = lkf_upg_gpu_ms;
            obs_gpu.valid = true;
            cal_db.record(sig, obs_gpu);
        }

        std::string lkf_upg_chosen = "CPU_Par";
        double lkf_upg_adap_ms = measure([&](std::size_t c) {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::LKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::UPGRADED;
            sig.solver = kf::adaptive::GainSolver::CHOLESKY;
            sig.valid = true;

            kf::adaptive::BackendFunctions bfn{};
            bfn.cpu_execute = [&]() -> bool {
                if (c >= 64) {
                    run_lkf_upg_par(c);
                    lkf_upg_chosen = "CPU_Par";
                } else {
                    run_lkf_upg_seq(c);
                    lkf_upg_chosen = "CPU_Seq";
                }
                return true;
            };
            bfn.gpu_execute = [&]() -> bool {
                run_lkf_upg_gpu(c);
                lkf_upg_chosen = "CUDA_GPU";
                return true;
            };
            kf::adaptive::AdaptiveExecutionResult res{};
            exec_lkf_upg.execute(sig, bfn, res);
        });

        lkf_table.push_back({
            N,
            lkf_orig_seq_ms, lkf_orig_par_ms, lkf_orig_gpu_ms, lkf_orig_adap_ms,
            lkf_upg_par_ms, lkf_upg_seq_ms, lkf_upg_gpu_ms, lkf_upg_adap_ms,
            lkf_upg_chosen,
            lkf_orig_seq_ms / lkf_upg_adap_ms,
            lkf_orig_adap_ms / lkf_upg_adap_ms,
            ((lkf_orig_seq_ms - lkf_upg_adap_ms) / lkf_orig_seq_ms) * 100.0,
            (static_cast<double>(N) / (lkf_upg_adap_ms * 1e-3)) / 1e6
        });

        // ==================== 2. EKF VARIANTS ====================
        auto run_ekf_orig_seq = [&](std::size_t c) {
            for (std::size_t i = 0; i < c; ++i) {
                ekf_out[i] = ekf_t[i];
                kf::ekf::original::original_sequential_step(ekf_out[i], ekf_m[i], dt, sigma_a);
            }
        };
        auto run_ekf_orig_par = [&](std::size_t c) {
            kf::ekf::original::original_parallel_step(
                ekf_t.data(), ekf_m.data(), c, dt, sigma_a, ekf_out.data());
        };
        auto run_ekf_orig_gpu = [&](std::size_t c) {
            kf::ekf::original::original_ekf_gpu_batch(
                ekf_t.data(), ekf_m.data(), ekf_out.data(), c, ekf_orig_opts);
        };

        double ekf_orig_seq_ms = measure(run_ekf_orig_seq);
        double ekf_orig_par_ms = measure(run_ekf_orig_par);
        double ekf_orig_gpu_ms = measure(run_ekf_orig_gpu);

        {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::EKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::ORIGINAL;
            sig.solver = kf::adaptive::GainSolver::GAUSS_JORDAN;
            sig.valid = true;

            kf::adaptive::PerformanceObservation obs_cpu{};
            obs_cpu.device = kf::adaptive::ExecutionDevice::CPU;
            obs_cpu.track_count = N;
            obs_cpu.execution_ms = std::min(ekf_orig_seq_ms, ekf_orig_par_ms);
            obs_cpu.valid = true;
            cal_db.record(sig, obs_cpu);

            kf::adaptive::PerformanceObservation obs_gpu{};
            obs_gpu.device = kf::adaptive::ExecutionDevice::GPU;
            obs_gpu.track_count = N;
            obs_gpu.execution_ms = ekf_orig_gpu_ms;
            obs_gpu.valid = true;
            cal_db.record(sig, obs_gpu);
        }

        double ekf_orig_adap_ms = measure([&](std::size_t c) {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::EKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::ORIGINAL;
            sig.solver = kf::adaptive::GainSolver::GAUSS_JORDAN;
            sig.valid = true;

            kf::adaptive::BackendFunctions bfn{};
            bfn.cpu_execute = [&]() -> bool {
                if (c >= 32) run_ekf_orig_par(c);
                else run_ekf_orig_seq(c);
                return true;
            };
            bfn.gpu_execute = [&]() -> bool {
                run_ekf_orig_gpu(c);
                return true;
            };
            kf::adaptive::AdaptiveExecutionResult res{};
            exec_ekf_orig.execute(sig, bfn, res);
        });

        auto run_ekf_upg_seq = [&](std::size_t c) {
            for (std::size_t i = 0; i < c; ++i) {
                ekf_out[i] = ekf_t[i];
                kf::ekf::upgraded::upgraded_sequential_step(ekf_out[i], ekf_m[i], ekf_p);
            }
        };
        auto run_ekf_upg_par = [&](std::size_t c) {
            kf::ekf::upgraded::upgraded_parallel_step(
                ekf_t.data(), ekf_m.data(), c, ekf_p, ekf_out.data());
        };
        auto run_ekf_upg_gpu = [&](std::size_t c) {
            kf::ekf::upgraded::upgraded_batch_cuda_ptr(
                ekf_t.data(), ekf_m.data(), c, ekf_p, ekf_out.data(), nullptr);
        };

        double ekf_upg_par_ms = measure(run_ekf_upg_par);
        double ekf_upg_seq_ms = measure(run_ekf_upg_seq);
        double ekf_upg_gpu_ms = measure(run_ekf_upg_gpu);

        {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::EKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::UPGRADED;
            sig.solver = kf::adaptive::GainSolver::CHOLESKY;
            sig.valid = true;

            kf::adaptive::PerformanceObservation obs_cpu{};
            obs_cpu.device = kf::adaptive::ExecutionDevice::CPU;
            obs_cpu.track_count = N;
            obs_cpu.execution_ms = std::min(ekf_upg_seq_ms, ekf_upg_par_ms);
            obs_cpu.valid = true;
            cal_db.record(sig, obs_cpu);

            kf::adaptive::PerformanceObservation obs_gpu{};
            obs_gpu.device = kf::adaptive::ExecutionDevice::GPU;
            obs_gpu.track_count = N;
            obs_gpu.execution_ms = ekf_upg_gpu_ms;
            obs_gpu.valid = true;
            cal_db.record(sig, obs_gpu);
        }

        std::string ekf_upg_chosen = "CPU_Par";
        double ekf_upg_adap_ms = measure([&](std::size_t c) {
            kf::adaptive::WorkloadSignature sig{};
            sig.track_count = N;
            sig.update_fraction = 1.0;
            sig.filter = kf::adaptive::FilterType::EKF;
            sig.algorithm = kf::adaptive::AlgorithmVersion::UPGRADED;
            sig.solver = kf::adaptive::GainSolver::CHOLESKY;
            sig.valid = true;

            kf::adaptive::BackendFunctions bfn{};
            bfn.cpu_execute = [&]() -> bool {
                if (c >= 32) {
                    run_ekf_upg_par(c);
                    ekf_upg_chosen = "CPU_Par";
                } else {
                    run_ekf_upg_seq(c);
                    ekf_upg_chosen = "CPU_Seq";
                }
                return true;
            };
            bfn.gpu_execute = [&]() -> bool {
                run_ekf_upg_gpu(c);
                ekf_upg_chosen = "CUDA_GPU";
                return true;
            };
            kf::adaptive::AdaptiveExecutionResult res{};
            exec_ekf_upg.execute(sig, bfn, res);
        });

        ekf_table.push_back({
            N,
            ekf_orig_seq_ms, ekf_orig_par_ms, ekf_orig_gpu_ms, ekf_orig_adap_ms,
            ekf_upg_par_ms, ekf_upg_seq_ms, ekf_upg_gpu_ms, ekf_upg_adap_ms,
            ekf_upg_chosen,
            ekf_orig_seq_ms / ekf_upg_adap_ms,
            ekf_orig_adap_ms / ekf_upg_adap_ms,
            ((ekf_orig_seq_ms - ekf_upg_adap_ms) / ekf_orig_seq_ms) * 100.0,
            (static_cast<double>(N) / (ekf_upg_adap_ms * 1e-3)) / 1e6
        });
    }

    auto print_and_save = [](const std::string& title,
                             const std::string& prefix,
                             const std::string& csv_path,
                             const std::vector<BenchRow>& rows) {
        std::ofstream csv(csv_path);
        csv << "Benchmark_Workload,"
            << prefix << "_Original_Sequential_ms,"
            << prefix << "_Original_Parallel_ms,"
            << prefix << "_Original_GPU_ms,"
            << prefix << "_Original_Adaptive_ms,"
            << prefix << "_Upgraded_Parallel_ms,"
            << prefix << "_Upgraded_Sequential_ms,"
            << prefix << "_Upgraded_GPU_ms,"
            << prefix << "_Upgraded_Adaptive_ms,"
            << "Selected_Backend,Speedup_vs_Orig_Seq_x,Speedup_vs_Orig_Adaptive_x,Time_Saved_Pct,Throughput_Million_Tracks_Per_Sec\n";

        std::cout << std::fixed << std::setprecision(4);
        std::cout << "\n========================================================================================================================================================================================================\n";
        std::cout << title << "\n";
        std::cout << "========================================================================================================================================================================================================\n";
        std::cout << std::setw(11) << "Workload" << " | "
                  << std::setw(11) << "Orig_Seq" << " | "
                  << std::setw(11) << "Orig_Par" << " | "
                  << std::setw(11) << "Orig_GPU" << " | "
                  << std::setw(11) << "Orig_Adapt" << " | "
                  << std::setw(11) << "Upg_Par" << " | "
                  << std::setw(11) << "Upg_Seq" << " | "
                  << std::setw(11) << "Upg_GPU" << " | "
                  << std::setw(11) << "Upg_Adapt" << " | "
                  << std::setw(8)  << "Backend" << " | "
                  << std::setw(10) << "Faster_Seq" << " | "
                  << std::setw(10) << "Faster_Adp" << " | "
                  << std::setw(10) << "Saved_%" << " | "
                  << std::setw(11) << "Rate(M/s)" << "\n";
        std::cout << "--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------\n";

        for (const auto& r : rows) {
            csv << r.n << ","
                << r.orig_seq << "," << r.orig_par << "," << r.orig_gpu << "," << r.orig_adap << ","
                << r.upg_par << "," << r.upg_seq << "," << r.upg_gpu << "," << r.upg_adap << ","
                << r.upg_backend << ","
                << std::setprecision(2) << r.speedup_seq << ","
                << r.speedup_adp << ","
                << r.time_saved_pct << ","
                << r.throughput_m_per_s << std::setprecision(4) << "\n";

            std::cout << std::setw(11) << r.n << " | "
                      << std::setw(11) << r.orig_seq << " | "
                      << std::setw(11) << r.orig_par << " | "
                      << std::setw(11) << r.orig_gpu << " | "
                      << std::setw(11) << r.orig_adap << " | "
                      << std::setw(11) << r.upg_par << " | "
                      << std::setw(11) << r.upg_seq << " | "
                      << std::setw(11) << r.upg_gpu << " | "
                      << std::setw(11) << r.upg_adap << " | "
                      << std::setw(8)  << r.upg_backend << " | "
                      << std::setw(9)  << std::setprecision(2) << r.speedup_seq << "x | "
                      << std::setw(9)  << r.speedup_adp << "x | "
                      << std::setw(9)  << r.time_saved_pct << "% | "
                      << std::setw(11) << r.throughput_m_per_s << std::setprecision(4) << "\n";
        }
    };

    print_and_save(
        "TABLE 1: LINEAR KALMAN FILTER (LKF) - REAL EXECUTION & SPEEDUP REPORT (32 TO 10 CRORE = 100,000,000 TRACKS)",
        "LKF",
        "results/csv/table1_lkf_32_to_10crore.csv",
        lkf_table);

    print_and_save(
        "TABLE 2: EXTENDED KALMAN FILTER (EKF) - REAL EXECUTION & SPEEDUP REPORT (32 TO 10 CRORE = 100,000,000 TRACKS)",
        "EKF",
        "results/csv/table2_ekf_32_to_10crore.csv",
        ekf_table);

    std::cout << "\nRewrote CSVs with Speedup (x Faster), Time Saved (%), and Throughput (Million Tracks/s):\n";
    std::cout << " - results/csv/table1_lkf_32_to_10crore.csv\n";
    std::cout << " - results/csv/table2_ekf_32_to_10crore.csv\n";
    return 0;
}
