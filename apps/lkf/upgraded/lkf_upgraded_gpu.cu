#include "lkf/upgraded/lkf_upgraded_gpu.hpp"
#include "common/timing.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t batch_size = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 16384u;

    if (!kf::lkf::upgraded::upgraded_cuda_available()) {
        std::cerr << "CUDA device unavailable for LKF Upgraded GPU.\n";
        return 1;
    }

    std::vector<kf::lkf::upgraded::Track> in_tracks(batch_size);
    std::vector<kf::lkf::upgraded::Track> out_tracks;
    std::vector<kf::lkf::upgraded::Measurement> meas(batch_size);

    for (std::size_t i = 0; i < batch_size; ++i) {
        const double offset = static_cast<double>(i) * 0.05;
        in_tracks[i].state.value = {100.0 + offset, -40.0 + offset, 20.0 + offset, 2.5, -1.0, 0.25};
        in_tracks[i].covariance.A = {4.0, 0.0, 0.0, 0.0, 4.0, 0.0, 0.0, 0.0, 4.0};
        in_tracks[i].covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
        meas[i].position = {100.12 + offset, -40.05 + offset, 20.01 + offset};
        meas[i].R = {0.25, 0.0, 0.0, 0.0, 0.25, 0.0, 0.0, 0.0, 0.25};
    }

    const kf::lkf::upgraded::Parameters params{0.05, 0.5};

    double kernel_ms = 0.0;
    kf::common::Stopwatch sw;
    if (!kf::lkf::upgraded::upgraded_batch_cuda(in_tracks, meas, params, out_tracks, &kernel_ms)) {
        std::cerr << "LKF Upgraded CUDA batch execution failed.\n";
        return 1;
    }
    const double e2e_ms = sw.elapsed_milliseconds();

    std::cout << "[LKF Upgraded GPU] tracks=" << batch_size
              << " kernel_ms=" << kernel_ms
              << " e2e_ms=" << e2e_ms
              << " track0_x=" << out_tracks[0].state.value[0] << '\n';
    return 0;
}
