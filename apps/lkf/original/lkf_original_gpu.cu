#include "lkf/lkf_original_gpu.hpp"
#include "common/timing.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t batch_size = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 16384u;

    if (!kf::lkf::original::original_cuda_available()) {
        std::cerr << "CUDA device unavailable for LKF Original GPU.\n";
        return 1;
    }

    std::vector<kf::lkf::original::Track> tracks(batch_size);
    std::vector<kf::lkf::Measurement> meas(batch_size);

    for (std::size_t i = 0; i < batch_size; ++i) {
        const double offset = static_cast<double>(i) * 0.05;
        tracks[i].state.value = {100.0 + offset, -40.0 + offset, 20.0 + offset, 2.5, -1.0, 0.25};
        tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
        meas[i].position = {100.12 + offset, -40.05 + offset, 20.01 + offset};
        meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
    }

    kf::lkf::FilterParameters params{};
    params.dt = 0.05;
    params.acceleration_noise_std = 0.5;

    std::vector<kf::lkf::original::Track> out_tracks;
    double kernel_ms = 0.0;

    kf::common::Stopwatch sw;
    if (!kf::lkf::original::original_batch_cuda(tracks, meas, params, out_tracks, &kernel_ms)) {
        std::cerr << "LKF Original CUDA batch execution failed.\n";
        return 1;
    }
    const double e2e_ms = sw.elapsed_milliseconds();

    std::cout << "[LKF Original GPU] tracks=" << batch_size
              << " kernel_ms=" << kernel_ms
              << " e2e_ms=" << e2e_ms
              << " track0_x=" << out_tracks[0].state.value[0] << '\n';
    return 0;
}
