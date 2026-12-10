#include "lkf/original/lkf_original.hpp"
#include "common/timing.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t batch_size = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 4096u;
    const double dt = 0.05;
    const double accel_std = 0.5;
    const double accel_var = accel_std * accel_std;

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

    kf::common::Stopwatch sw;
    for (std::size_t i = 0; i < batch_size; ++i) {
        kf::common::LkfState next_state{};
        kf::common::LkfCovariance next_cov{};
        if (!kf::lkf::original::original_lkf_step(
                states[i], covs[i], meas[i], dt, accel_var, next_state, next_cov)) {
            std::cerr << "LKF Original CPU sequential update failed at track " << i << '\n';
            return 1;
        }
        states[i] = next_state;
        covs[i] = next_cov;
    }
    const double elapsed_ms = sw.elapsed_milliseconds();

    std::cout << "[LKF Original CPU Sequential] tracks=" << batch_size
              << " elapsed_ms=" << elapsed_ms
              << " track0_x=" << states[0].value[0] << '\n';
    return 0;
}
