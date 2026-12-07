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

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

double max_diff_lkf(const kf::LkfState& s1, const kf::LkfCovariance& c1,
                    const kf::LkfState& s2, const kf::LkfCovariance& c2) {
    double d = 0.0;
    for (int i = 0; i < 6; ++i) d = std::max(d, std::abs(s1.x[i] - s2.x[i]));
    for (int i = 0; i < 9; ++i) {
        d = std::max(d, std::abs(c1.A[i] - c2.A[i]));
        d = std::max(d, std::abs(c1.C[i] - c2.C[i]));
        d = std::max(d, std::abs(c1.D[i] - c2.D[i]));
    }
    return d;
}

double max_diff_ekf(const kf::common::EkfTrack& t1, const kf::common::EkfTrack& t2) {
    double d = 0.0;
    for (int i = 0; i < 6; ++i) d = std::max(d, std::abs(t1.state.value[i] - t2.state.value[i]));
    for (int i = 0; i < 9; ++i) {
        d = std::max(d, std::abs(t1.covariance.A[i] - t2.covariance.A[i]));
        d = std::max(d, std::abs(t1.covariance.C[i] - t2.covariance.C[i]));
        d = std::max(d, std::abs(t1.covariance.D[i] - t2.covariance.D[i]));
    }
    return d;
}

} // namespace

int main() {
    constexpr std::size_t N = 64;
    constexpr double dt = 0.1;
    constexpr double sigma_a = 1.25;
    constexpr double q_var = sigma_a * sigma_a;
    constexpr double kTol = 1e-11;

    // --- Test 1: Original LKF vs Upgraded LKF (CPU Seq, CPU Parallel, CUDA GPU) ---
    std::vector<kf::LkfState> lkf_states(N);
    std::vector<kf::LkfCovariance> lkf_covs(N);
    std::vector<kf::LkfMeasurement> lkf_meas(N);
    std::vector<kf::lkf::upgraded::Track> lkf_upg_in(N);

    for (std::size_t i = 0; i < N; ++i) {
        const double f = static_cast<double>(i + 1);
        lkf_states[i].x = {100.0 + 3.0 * f, -50.0 + 2.0 * f, 40.0 + f, 12.0, -4.5, 1.5};
        lkf_covs[i].A = {4.0, 0.2, 0.1, 0.2, 5.0, 0.15, 0.1, 0.15, 3.5};
        lkf_covs[i].C = {0.5, 0.05, 0.0, 0.04, 0.6, 0.02, 0.0, 0.01, 0.4};
        lkf_covs[i].D = {1.5, 0.1, 0.0, 0.1, 1.8, 0.05, 0.0, 0.05, 1.2};

        lkf_meas[i].position = {
            lkf_states[i].x[0] + dt * lkf_states[i].x[3] + 0.35,
            lkf_states[i].x[1] + dt * lkf_states[i].x[4] - 0.25,
            lkf_states[i].x[2] + dt * lkf_states[i].x[5] + 0.15
        };
        lkf_meas[i].R = {1.2, 0.08, 0.02, 0.08, 1.4, 0.04, 0.02, 0.04, 1.1};

        lkf_upg_in[i].state = lkf_states[i];
        lkf_upg_in[i].covariance = lkf_covs[i];
    }

    std::vector<kf::LkfState> lkf_orig_s(N);
    std::vector<kf::LkfCovariance> lkf_orig_c(N);
    for (std::size_t i = 0; i < N; ++i) {
        if (!kf::lkf::original::original_lkf_step(
                lkf_states[i], lkf_covs[i], lkf_meas[i], dt, q_var, lkf_orig_s[i], lkf_orig_c[i])) {
            std::cerr << "[FAIL] Original LKF CPU failed at track " << i << "\n";
            return 1;
        }
    }

    kf::lkf::upgraded::Parameters lkf_params{dt, sigma_a};
    std::vector<kf::lkf::upgraded::Track> lkf_upg_seq = lkf_upg_in;
    for (std::size_t i = 0; i < N; ++i) {
        if (!kf::lkf::upgraded::upgraded_sequential_step(lkf_upg_seq[i], lkf_meas[i], lkf_params)) {
            std::cerr << "[FAIL] Upgraded LKF CPU sequential failed at track " << i << "\n";
            return 1;
        }
        const double err = max_diff_lkf(lkf_orig_s[i], lkf_orig_c[i], lkf_upg_seq[i].state, lkf_upg_seq[i].covariance);
        if (err > kTol) {
            std::cerr << "[FAIL] LKF CPU mismatch: " << err << "\n";
            return 1;
        }
    }

    std::vector<kf::lkf::upgraded::Track> lkf_upg_par(N);
    if (!kf::lkf::upgraded::upgraded_parallel_step(
            lkf_upg_in.data(), lkf_meas.data(), N, lkf_params, lkf_upg_par.data())) {
        std::cerr << "[FAIL] Upgraded LKF CPU parallel failed\n";
        return 1;
    }
    for (std::size_t i = 0; i < N; ++i) {
        const double err = max_diff_lkf(lkf_orig_s[i], lkf_orig_c[i], lkf_upg_par[i].state, lkf_upg_par[i].covariance);
        if (err > kTol) {
            std::cerr << "[FAIL] LKF OpenMP mismatch: " << err << "\n";
            return 1;
        }
    }
    std::cout << "[PASS] Original LKF vs Upgraded LKF (CPU Sequential & OpenMP Parallel) exact match (< 1e-11)\n";

#ifdef LKF_EKF_HAS_CUDA
    if (kf::lkf::upgraded::upgraded_cuda_available()) {
        std::vector<kf::lkf::upgraded::Track> lkf_upg_gpu;
        double ms = 0.0;
        if (!kf::lkf::upgraded::upgraded_batch_cuda(lkf_upg_in, lkf_meas, lkf_params, lkf_upg_gpu, &ms)) {
            std::cerr << "[FAIL] Upgraded LKF CUDA failed\n";
            return 1;
        }
        for (std::size_t i = 0; i < N; ++i) {
            const double err = max_diff_lkf(lkf_orig_s[i], lkf_orig_c[i], lkf_upg_gpu[i].state, lkf_upg_gpu[i].covariance);
            if (err > kTol) {
                std::cerr << "[FAIL] LKF CUDA mismatch: " << err << "\n";
                return 1;
            }
        }
        std::cout << "[PASS] Upgraded LKF CUDA GPU exact match (< 1e-11, kernel=" << ms << " ms)\n";
    }
#endif

    // --- Test 2: Original EKF vs Upgraded EKF (CPU Seq, CPU Parallel, CUDA GPU) ---
    std::vector<kf::common::EkfTrack> ekf_in(N);
    std::vector<kf::common::EkfMeasurement> ekf_meas(N);
    for (std::size_t i = 0; i < N; ++i) {
        const double f = static_cast<double>(i + 1);
        const double x = 120.0 + 2.5 * f, y = 80.0 - 1.5 * f, z = 45.0 + 0.8 * f;
        ekf_in[i].state.value = {x, y, z, 10.0, -3.0, 1.2};
        ekf_in[i].covariance.A = {4.0, 0.2, 0.1, 0.2, 5.0, 0.15, 0.1, 0.15, 3.5};
        ekf_in[i].covariance.C = {0.5, 0.05, 0.0, 0.04, 0.6, 0.02, 0.0, 0.01, 0.4};
        ekf_in[i].covariance.D = {1.5, 0.1, 0.0, 0.1, 1.8, 0.05, 0.0, 0.05, 1.2};

        const double px = x + dt * 10.0, py = y - dt * 3.0, pz = z + dt * 1.2;
        const double rxy = std::hypot(px, py);
        const double rng = std::hypot(rxy, pz);
        ekf_meas[i].value = {rng + 0.4, std::atan2(py, px) + 0.002, std::atan2(pz, rxy) - 0.001};
        ekf_meas[i].R = {0.8, 0.0005, 0.0002, 0.0005, 0.0004, 0.0001, 0.0002, 0.0001, 0.0004};
        ekf_meas[i].valid = true;
    }

    std::vector<kf::common::EkfTrack> ekf_orig_seq = ekf_in;
    for (std::size_t i = 0; i < N; ++i) {
        if (!kf::ekf::original::original_sequential_step(ekf_orig_seq[i], ekf_meas[i], dt, sigma_a)) {
            std::cerr << "[FAIL] Original EKF CPU sequential failed at track " << i << "\n";
            return 1;
        }
    }

    kf::ekf::upgraded::Parameters ekf_params{dt, sigma_a};
    std::vector<kf::common::EkfTrack> ekf_upg_seq = ekf_in;
    for (std::size_t i = 0; i < N; ++i) {
        if (!kf::ekf::upgraded::upgraded_sequential_step(ekf_upg_seq[i], ekf_meas[i], ekf_params)) {
            std::cerr << "[FAIL] Upgraded EKF CPU sequential failed at track " << i << "\n";
            return 1;
        }
        const double err = max_diff_ekf(ekf_orig_seq[i], ekf_upg_seq[i]);
        if (err > kTol) {
            std::cerr << "[FAIL] EKF CPU mismatch: " << err << "\n";
            return 1;
        }
    }

    std::vector<kf::common::EkfTrack> ekf_upg_par(N);
    if (!kf::ekf::upgraded::upgraded_parallel_step(
            ekf_in.data(), ekf_meas.data(), N, ekf_params, ekf_upg_par.data())) {
        std::cerr << "[FAIL] Upgraded EKF CPU parallel failed\n";
        return 1;
    }
    for (std::size_t i = 0; i < N; ++i) {
        const double err = max_diff_ekf(ekf_orig_seq[i], ekf_upg_par[i]);
        if (err > kTol) {
            std::cerr << "[FAIL] EKF OpenMP mismatch: " << err << "\n";
            return 1;
        }
    }
    std::cout << "[PASS] Original EKF vs Upgraded EKF (CPU Sequential & OpenMP Parallel) exact match (< 1e-11)\n";

#ifdef LKF_EKF_HAS_CUDA
    if (kf::ekf::upgraded::upgraded_cuda_available()) {
        std::vector<kf::common::EkfTrack> ekf_orig_gpu(N);
        kf::ekf::original::GpuBatchOptions orig_opts{dt, sigma_a};
        if (kf::ekf::original::original_ekf_gpu_batch(
                ekf_in.data(), ekf_meas.data(), ekf_orig_gpu.data(), N, orig_opts) != cudaSuccess) {
            std::cerr << "[FAIL] Original EKF CUDA failed\n";
            return 1;
        }

        std::vector<kf::common::EkfTrack> ekf_upg_gpu;
        double ms = 0.0;
        if (!kf::ekf::upgraded::upgraded_batch_cuda(ekf_in, ekf_meas, ekf_params, ekf_upg_gpu, &ms)) {
            std::cerr << "[FAIL] Upgraded EKF CUDA failed\n";
            return 1;
        }

        for (std::size_t i = 0; i < N; ++i) {
            const double e1 = max_diff_ekf(ekf_orig_seq[i], ekf_orig_gpu[i]);
            const double e2 = max_diff_ekf(ekf_orig_seq[i], ekf_upg_gpu[i]);
            if (e1 > kTol || e2 > kTol) {
                std::cerr << "[FAIL] EKF CUDA mismatch: orig_gpu=" << e1 << ", upg_gpu=" << e2 << "\n";
                return 1;
            }
        }
        std::cout << "[PASS] Original EKF GPU & Upgraded EKF GPU exact match (< 1e-11, kernel=" << ms << " ms)\n";
    }
#endif

    std::cout << "\nALL 4 FILTER VARIANTS VERIFIED SUCCESSFULLY!\n";
    return 0;
}


