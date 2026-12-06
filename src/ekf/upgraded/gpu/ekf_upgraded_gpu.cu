#include <cuda_runtime.h>
#include <cstddef>

namespace lkf_ekf::ekf::upgraded {

__global__ void upgraded_ekf_prediction(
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

cudaError_t launch_upgraded_ekf_prediction(
    double* states,
    std::size_t count,
    double dt,
    cudaStream_t stream)
{
    if (!count)
        return cudaSuccess;

    constexpr int threads = 128;

    upgraded_ekf_prediction<<<
        static_cast<unsigned>((count + threads - 1) / threads),
        threads, 0, stream
    >>>(states, count, dt);

    return cudaGetLastError();
}

} // namespace lkf_ekf::ekf::upgraded
