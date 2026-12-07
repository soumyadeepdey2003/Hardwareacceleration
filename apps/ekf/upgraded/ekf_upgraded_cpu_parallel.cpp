#include "ekf/upgraded/ekf_upgraded.hpp"
#include "common/timing.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t batch_size = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 4096u;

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

    const kf::ekf::upgraded::Parameters params{0.05, 0.5};

    kf::common::Stopwatch sw;
    if (!kf::ekf::upgraded::upgraded_parallel_step(
            in_tracks.data(), meas.data(), batch_size, params, out_tracks.data())) {
        std::cerr << "EKF Upgraded CPU parallel batch failed.\n";
        return 1;
    }
    const double elapsed_ms = sw.elapsed_milliseconds();

    std::cout << "[EKF Upgraded CPU Parallel] tracks=" << batch_size
              << " elapsed_ms=" << elapsed_ms
              << " track0_x=" << out_tracks[0].state.value[0] << '\n';
    return 0;
}
