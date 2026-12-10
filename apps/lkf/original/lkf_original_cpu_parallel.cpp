#include "lkf/original/lkf_original.hpp"
#include "common/timing.hpp"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

int main(int argc, char** argv) {
    const std::size_t batch_size = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 4096u;
    const double dt = 0.05;
    const double accel_std = 0.5;
    const double accel_var = accel_std * accel_std;

    std::vector<kf::common::LkfState> in_states(batch_size);
    std::vector<kf::common::LkfCovariance> in_covs(batch_size);
    std::vector<kf::common::LkfMeasurement> meas(batch_size);
    std::vector<kf::common::LkfState> out_states(batch_size);
    std::vector<kf::common::LkfCovariance> out_covs(batch_size);

    for (std::size_t i = 0; i < batch_size; ++i) {
        const double offset = static_cast<double>(i) * 0.05;
        in_states[i].value = {100.0 + offset, -40.0 + offset, 20.0 + offset, 2.5, -1.0, 0.25};
        in_covs[i].A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        in_covs[i].D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
        meas[i].position = {100.12 + offset, -40.05 + offset, 20.01 + offset};
        meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
    }

    std::atomic<bool> all_ok{true};
    kf::common::Stopwatch sw;

#ifdef _OPENMP
    #pragma omp parallel for schedule(static)
#endif
    for (std::ptrdiff_t idx = 0; idx < static_cast<std::ptrdiff_t>(batch_size); ++idx) {
        const std::size_t i = static_cast<std::size_t>(idx);
        if (!kf::lkf::original::original_lkf_step(
                in_states[i], in_covs[i], meas[i], dt, accel_var, out_states[i], out_covs[i])) {
            all_ok.store(false, std::memory_order_relaxed);
        }
    }

    const double elapsed_ms = sw.elapsed_milliseconds();
    if (!all_ok.load()) {
        std::cerr << "LKF Original CPU parallel batch failed.\n";
        return 1;
    }

    std::cout << "[LKF Original CPU Parallel] tracks=" << batch_size
              << " elapsed_ms=" << elapsed_ms
              << " track0_x=" << out_states[0].value[0] << '\n';
    return 0;
}
