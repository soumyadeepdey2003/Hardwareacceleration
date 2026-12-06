#include <cuda_runtime.h>
#include <iostream>

int main() {
    int count = 0;
    cudaError_t error = cudaGetDeviceCount(&count);

    if (error != cudaSuccess || count == 0) {
        std::cout << "SKIP: CUDA device unavailable\n";
        return 77;
    }

    std::cout << "CUDA devices: " << count << "\n";
    return 0;
}
