#include <cuda_runtime.h>
#include <cstddef>

namespace lkf_ekf::ekf::original {

__global__ void ekf_prediction_kernel(
    double* states,
    std::size_t count,
    double dt)
{
    const std::size_t id =
        blockIdx.x * blockDim.x + threadIdx.x;

    if (id >= count)
        return;

    double* x = states + id * 6;

    x[0] += dt * x[3];
    x[1] += dt * x[4];
    x[2] += dt * x[5];
}

cudaError_t launch_ekf_prediction(
    double* device_states,
    std::size_t count,
    double dt,
    cudaStream_t stream)
{
    if (count == 0)
        return cudaSuccess;

    constexpr unsigned threads = 128;

    const unsigned blocks =
        static_cast<unsigned>((count + threads - 1) / threads);

    ekf_prediction_kernel<<<blocks, threads, 0, stream>>>(
        device_states, count, dt);

    return cudaGetLastError();
}

} // namespace lkf_ekf::ekf::original
