#include "ekf/original/ekf_original_gpu.hpp"
#include "ekf/original/gpu/ekf_original_gpu_stages.cuh"

#include <cuda_runtime.h>
#include <cmath>
#include <cstddef>
#include <vector>

namespace kf::ekf::original {
namespace {

__global__ void original_ekf_batch_kernel(
    const EkfTrack* input_tracks,
    const EkfMeasurement* measurements,
    EkfTrack* output_tracks,
    int* status,
    std::size_t count,
    double dt,
    double acceleration_noise_std)
{
    const std::size_t n =
        static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
    if (n >= count)
        return;

    gpu_detail::OriginalEkfGpuWorkspace w{};
    w.dt = dt;
    w.acceleration_noise_std = acceleration_noise_std;
    w.measurement_valid = measurements[n].valid ? 1 : 0;

    const double* in_x = reinterpret_cast<const double*>(&input_tracks[n].state.value);
    const double* in_A = reinterpret_cast<const double*>(&input_tracks[n].covariance.A);
    const double* in_C = reinterpret_cast<const double*>(&input_tracks[n].covariance.C);
    const double* in_D = reinterpret_cast<const double*>(&input_tracks[n].covariance.D);
    const double* meas_z = reinterpret_cast<const double*>(&measurements[n].value);
    const double* meas_R = reinterpret_cast<const double*>(&measurements[n].R);

    double* out_x = reinterpret_cast<double*>(&output_tracks[n].state.value);
    double* out_A = reinterpret_cast<double*>(&output_tracks[n].covariance.A);
    double* out_C = reinterpret_cast<double*>(&output_tracks[n].covariance.C);
    double* out_D = reinterpret_cast<double*>(&output_tracks[n].covariance.D);

    for (int i = 0; i < 6; ++i)
        w.input_x[i] = in_x[i];

    for (int i = 0; i < 9; ++i) {
        w.input_A[i] = in_A[i];
        w.input_C[i] = in_C[i];
        w.input_D[i] = in_D[i];
        w.measurement_R[i] = meas_R[i];
    }

    for (int i = 0; i < 3; ++i)
        w.measurement_z[i] = meas_z[i];

    if (!gpu_detail::original_ekf_gpu_stage_01_state_prediction(&w)) { status[n] = 0; return; }
    if (!gpu_detail::original_ekf_gpu_stage_02_covariance_prediction(&w)) { status[n] = 0; return; }

    if (w.measurement_valid == 0) {
        for (int i = 0; i < 6; ++i)
            out_x[i] = w.predicted_x[i];
        for (int i = 0; i < 9; ++i) {
            out_A[i] = w.predicted_A[i];
            out_C[i] = w.predicted_C[i];
            out_D[i] = w.predicted_D[i];
        }
        status[n] = 1;
        return;
    }

    if (!gpu_detail::original_ekf_gpu_stage_03_measurement_prediction(&w)) { status[n] = 0; return; }
    if (!gpu_detail::original_ekf_gpu_stage_04_measurement_jacobian(&w)) { status[n] = 0; return; }
    if (!gpu_detail::original_ekf_gpu_stage_05_innovation_calculation(&w)) { status[n] = 0; return; }
    if (!gpu_detail::original_ekf_gpu_stage_06_innovation_covariance(&w)) { status[n] = 0; return; }
    if (!gpu_detail::original_ekf_gpu_stage_07_kalman_gain(&w)) { status[n] = 0; return; }
    if (!gpu_detail::original_ekf_gpu_stage_08_state_correction(&w)) { status[n] = 0; return; }
    if (!gpu_detail::original_ekf_gpu_stage_09_joseph_covariance_correction(&w)) { status[n] = 0; return; }

    for (int i = 0; i < 6; ++i)
        out_x[i] = w.corrected_x[i];

    for (int i = 0; i < 9; ++i) {
        out_A[i] = w.corrected_A[i];
        out_C[i] = w.corrected_C[i];
        out_D[i] = w.corrected_D[i];
    }

    status[n] = 1;
}

} // namespace

cudaError_t original_ekf_gpu_batch(
    const EkfTrack* input,
    const EkfMeasurement* measurements,
    EkfTrack* output,
    std::size_t count,
    const GpuBatchOptions& options,
    cudaStream_t stream)
{
    if (count == 0)
        return cudaSuccess;

    if (!input || !measurements || !output)
        return cudaErrorInvalidValue;

    if (!std::isfinite(options.dt) || options.dt < 0.0 ||
        !std::isfinite(options.acceleration_noise_std) ||
        options.acceleration_noise_std < 0.0)
        return cudaErrorInvalidValue;

    EkfTrack* d_in = nullptr;
    EkfMeasurement* d_meas = nullptr;
    EkfTrack* d_out = nullptr;
    int* d_status = nullptr;

    const std::size_t track_bytes = count * sizeof(EkfTrack);
    const std::size_t meas_bytes = count * sizeof(EkfMeasurement);
    const std::size_t status_bytes = count * sizeof(int);

    cudaError_t err = cudaMalloc(&d_in, track_bytes);
    if (err != cudaSuccess) return err;

    err = cudaMalloc(&d_meas, meas_bytes);
    if (err != cudaSuccess) { cudaFree(d_in); return err; }

    err = cudaMalloc(&d_out, track_bytes);
    if (err != cudaSuccess) { cudaFree(d_in); cudaFree(d_meas); return err; }

    err = cudaMalloc(&d_status, status_bytes);
    if (err != cudaSuccess) { cudaFree(d_in); cudaFree(d_meas); cudaFree(d_out); return err; }

    err = cudaMemcpyAsync(d_in, input, track_bytes, cudaMemcpyHostToDevice, stream);
    if (err == cudaSuccess)
        err = cudaMemcpyAsync(d_meas, measurements, meas_bytes, cudaMemcpyHostToDevice, stream);
    if (err == cudaSuccess)
        err = cudaMemsetAsync(d_status, 0, status_bytes, stream);

    if (err == cudaSuccess) {
        constexpr unsigned threads = 128;
        const unsigned blocks = static_cast<unsigned>((count + threads - 1) / threads);
        original_ekf_batch_kernel<<<blocks, threads, 0, stream>>>(
            d_in, d_meas, d_out, d_status, count, options.dt, options.acceleration_noise_std);
        err = cudaGetLastError();
    }

    std::vector<int> h_status(count, 0);
    if (err == cudaSuccess)
        err = cudaMemcpyAsync(output, d_out, track_bytes, cudaMemcpyDeviceToHost, stream);
    if (err == cudaSuccess)
        err = cudaMemcpyAsync(h_status.data(), d_status, status_bytes, cudaMemcpyDeviceToHost, stream);
    if (err == cudaSuccess)
        err = cudaStreamSynchronize(stream);

    cudaFree(d_in);
    cudaFree(d_meas);
    cudaFree(d_out);
    cudaFree(d_status);

    if (err != cudaSuccess)
        return err;

    for (std::size_t i = 0; i < count; ++i) {
        if (h_status[i] != 1)
            return cudaErrorUnknown;
    }

    return cudaSuccess;
}

} // namespace kf::ekf::original
