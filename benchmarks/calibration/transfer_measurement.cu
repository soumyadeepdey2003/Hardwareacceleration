#include "common/timing.hpp"

#include <cuda_runtime.h>

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    int device_count = 0;
    if (cudaGetDeviceCount(&device_count) != cudaSuccess || device_count <= 0) {
        std::cerr << "No CUDA device available for PCIe transfer measurement.\n";
        return 1;
    }

    const std::size_t iterations = (argc > 1) ? static_cast<std::size_t>(std::stoull(argv[1])) : 10u;
    const std::vector<std::size_t> batch_sizes = {256, 1024, 4096, 16384, 65536, 262144};
    constexpr std::size_t bytes_per_track = 48 * sizeof(double);

    std::cout << "[PCIe Host-Device Transfer Measurement] bytes_per_track=" << bytes_per_track << "\n\n";
    std::cout << std::left
              << std::setw(12) << "Batch"
              << std::setw(14) << "Payload_KB"
              << std::setw(16) << "H2D_ms"
              << std::setw(16) << "D2H_ms"
              << std::setw(18) << "RoundTrip_ms" << '\n';

    std::cout << std::fixed << std::setprecision(4);
    for (std::size_t n : batch_sizes) {
        const std::size_t total_bytes = n * bytes_per_track;
        std::vector<double> host_buf(n * 48, 1.0);
        double* dev_buf = nullptr;
        if (cudaMalloc(&dev_buf, total_bytes) != cudaSuccess) {
            std::cerr << "cudaMalloc failed for batch " << n << '\n';
            return 1;
        }

        // Warmup
        cudaMemcpy(dev_buf, host_buf.data(), total_bytes, cudaMemcpyHostToDevice);
        cudaMemcpy(host_buf.data(), dev_buf, total_bytes, cudaMemcpyDeviceToHost);
        cudaDeviceSynchronize();

        double h2d_sum = 0.0;
        double d2h_sum = 0.0;
        for (std::size_t r = 0; r < iterations; ++r) {
            kf::common::Stopwatch sw_h2d;
            cudaMemcpy(dev_buf, host_buf.data(), total_bytes, cudaMemcpyHostToDevice);
            cudaDeviceSynchronize();
            h2d_sum += sw_h2d.elapsed_milliseconds();

            kf::common::Stopwatch sw_d2h;
            cudaMemcpy(host_buf.data(), dev_buf, total_bytes, cudaMemcpyDeviceToHost);
            cudaDeviceSynchronize();
            d2h_sum += sw_d2h.elapsed_milliseconds();
        }

        cudaFree(dev_buf);

        const double h2d_avg = h2d_sum / static_cast<double>(iterations);
        const double d2h_avg = d2h_sum / static_cast<double>(iterations);
        std::cout << std::left
                  << std::setw(12) << n
                  << std::setw(14) << (static_cast<double>(total_bytes) / 1024.0)
                  << std::setw(16) << h2d_avg
                  << std::setw(16) << d2h_avg
                  << std::setw(18) << (h2d_avg + d2h_avg) << '\n';
    }
    return 0;
}
