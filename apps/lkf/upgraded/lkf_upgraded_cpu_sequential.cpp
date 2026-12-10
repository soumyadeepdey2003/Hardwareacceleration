#include "lkf/upgraded/lkf_upgraded.hpp"
#include "common/timing.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t batch_size = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 4096u;

    std::vector<kf::lkf::upgraded::Track> tracks(batch_size);
    std::vector<kf::lkf::upgraded::Measurement> meas(batch_size);

    for (std::size_t i = 0; i < batch_size; ++i) {
        const double offset = static_cast<double>(i) * 0.05;
        tracks[i].state.value = {100.0 + offset, -40.0 + offset, 20.0 + offset, 2.5, -1.0, 0.25};
        tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
        meas[i].position = {100.12 + offset, -40.05 + offset, 20.01 + offset};
        meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
    }

    const kf::lkf::upgraded::Parameters params{0.05, 0.5};

    kf::common::Stopwatch sw;
    for (std::size_t i = 0; i < batch_size; ++i) {
        if (!kf::lkf::upgraded::upgraded_sequential_step(tracks[i], meas[i], params)) {
            std::cerr << "LKF Upgraded CPU sequential update failed at track " << i << '\n';
            return 1;
        }
    }
    const double elapsed_ms = sw.elapsed_milliseconds();

    std::cout << "[LKF Upgraded CPU Sequential] tracks=" << batch_size
              << " elapsed_ms=" << elapsed_ms
              << " track0_x=" << tracks[0].state.value[0] << '\n';
    return 0;
}
