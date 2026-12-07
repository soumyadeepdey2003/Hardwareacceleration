#include "lkf/lkf_original_gpu.hpp"
#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

#include <cuda_runtime.h>
#include <cmath>
#include <cstddef>
#include <vector>

namespace kf::lkf::original {
namespace {

__global__ void original_lkf_batch_kernel(
    const Track* input_tracks,
    const Measurement* measurements,
    Track* output_tracks,
    int* status,
    std::size_t count,
    double dt,
    double acceleration_variance)
{
    const std::size_t n =
        static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
    if (n >= count)
        return;

    kf::lkf::gpu_detail::OriginalLkfGpuWorkspace w{};
    w.dt = dt;
    w.acceleration_variance = acceleration_variance;
    w.measurement_valid = 1;

    const double* in_x = reinterpret_cast<const double*>(&input_tracks[n].state.value);
    const double* in_A = reinterpret_cast<const double*>(&input_tracks[n].covariance.A);
    const double* in_C = reinterpret_cast<const double*>(&input_tracks[n].covariance.C);
    const double* in_D = reinterpret_cast<const double*>(&input_tracks[n].covariance.D);
    const double* meas_z = reinterpret_cast<const double*>(&measurements[n].position);
    const double* meas_R = reinterpret_cast<const double*>(&measurements[n].R);

    for (int i = 0; i < 6; ++i)
        w.input_x[i] = in_x[i];

    for (int r = 0; r < 3; ++r) {
        w.measurement_z[r] = meas_z[r];
        for (int c = 0; c < 3; ++c) {
            w.measurement_R[r * 3 + c] = meas_R[r * 3 + c];
            w.input_P[r * 6 + c]             = in_A[r * 3 + c];
            w.input_P[r * 6 + (c + 3)]       = in_C[r * 3 + c];
            w.input_P[(r + 3) * 6 + c]       = in_C[c * 3 + r];
            w.input_P[(r + 3) * 6 + (c + 3)] = in_D[r * 3 + c];
        }
    }

    if (!kf::lkf::gpu_detail::original_lkf_gpu_stage_01_state_prediction(&w)) { status[n] = 0; return; }
    if (!kf::lkf::gpu_detail::original_lkf_gpu_stage_02_covariance_prediction(&w)) { status[n] = 0; return; }
    if (!kf::lkf::gpu_detail::original_lkf_gpu_stage_03_innovation_calculation(&w)) { status[n] = 0; return; }
    if (!kf::lkf::gpu_detail::original_lkf_gpu_stage_04_innovation_covariance(&w)) { status[n] = 0; return; }
    if (!kf::lkf::gpu_detail::original_lkf_gpu_stage_05_kalman_gain(&w)) { status[n] = 0; return; }
    if (!kf::lkf::gpu_detail::original_lkf_gpu_stage_06_state_correction(&w)) { status[n] = 0; return; }
    if (!kf::lkf::gpu_detail::original_lkf_gpu_stage_07_joseph_covariance_correction(&w)) { status[n] = 0; return; }

    double* out_x = reinterpret_cast<double*>(&output_tracks[n].state.value);
    double* out_A = reinterpret_cast<double*>(&output_tracks[n].covariance.A);
    double* out_C = reinterpret_cast<double*>(&output_tracks[n].covariance.C);
    double* out_D = reinterpret_cast<double*>(&output_tracks[n].covariance.D);

    for (int i = 0; i < 6; ++i)
        out_x[i] = w.corrected_x[i];

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            out_A[r * 3 + c] = w.corrected_P[r * 6 + c];
            out_C[r * 3 + c] = w.corrected_P[r * 6 + (c + 3)];
            out_D[r * 3 + c] = w.corrected_P[(r + 3) * 6 + (c + 3)];
        }
    }

    status[n] = 1;
}

} // namespace

bool original_cuda_available() noexcept {
    int count = 0;
    return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
}

bool original_batch_cuda(
    const std::vector<Track>& input,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::vector<Track>& output,
    double* kernel_ms)
{
    if (kernel_ms) *kernel_ms = 0.0;
    const std::size_t n = input.size();
    if (n == 0 || measurements.size() != n || !original_cuda_available())
        return false;

    if (!std::isfinite(parameters.dt) || parameters.dt < 0.0 ||
        !std::isfinite(parameters.acceleration_noise_std) ||
        parameters.acceleration_noise_std < 0.0)
        return false;

    const double q_var = parameters.acceleration_noise_std * parameters.acceleration_noise_std;

    Track* d_in = nullptr;
    Measurement* d_meas = nullptr;
    Track* d_out = nullptr;
    int* d_status = nullptr;
    cudaEvent_t start = nullptr, stop = nullptr;

    const std::size_t track_bytes = n * sizeof(Track);
    const std::size_t meas_bytes = n * sizeof(Measurement);
    const std::size_t status_bytes = n * sizeof(int);

    bool ok = true;
    if (cudaMalloc(&d_in, track_bytes) != cudaSuccess) ok = false;
    if (ok && cudaMalloc(&d_meas, meas_bytes) != cudaSuccess) ok = false;
    if (ok && cudaMalloc(&d_out, track_bytes) != cudaSuccess) ok = false;
    if (ok && cudaMalloc(&d_status, status_bytes) != cudaSuccess) ok = false;

    if (ok && cudaMemcpy(d_in, input.data(), track_bytes, cudaMemcpyHostToDevice) != cudaSuccess) ok = false;
    if (ok && cudaMemcpy(d_meas, measurements.data(), meas_bytes, cudaMemcpyHostToDevice) != cudaSuccess) ok = false;
    if (ok && cudaMemset(d_status, 0, status_bytes) != cudaSuccess) ok = false;

    if (ok && (cudaEventCreate(&start) != cudaSuccess || cudaEventCreate(&stop) != cudaSuccess))
        ok = false;

    if (ok) {
        constexpr unsigned threads = 128;
        const unsigned blocks = static_cast<unsigned>((n + threads - 1) / threads);
        if (cudaEventRecord(start) != cudaSuccess) ok = false;
        if (ok) {
            original_lkf_batch_kernel<<<blocks, threads>>>(
                d_in, d_meas, d_out, d_status, n, parameters.dt, q_var);
            if (cudaGetLastError() != cudaSuccess) ok = false;
        }
        if (ok && cudaEventRecord(stop) != cudaSuccess) ok = false;
        if (ok && cudaEventSynchronize(stop) != cudaSuccess) ok = false;
        if (ok && kernel_ms) {
            float ms = 0.0f;
            if (cudaEventElapsedTime(&ms, start, stop) != cudaSuccess) ok = false;
            else *kernel_ms = static_cast<double>(ms);
        }
    }

    std::vector<Track> result(n);
    std::vector<int> h_status(n, 0);
    if (ok && cudaMemcpy(result.data(), d_out, track_bytes, cudaMemcpyDeviceToHost) != cudaSuccess) ok = false;
    if (ok && cudaMemcpy(h_status.data(), d_status, status_bytes, cudaMemcpyDeviceToHost) != cudaSuccess) ok = false;

    if (start) cudaEventDestroy(start);
    if (stop) cudaEventDestroy(stop);
    if (d_in) cudaFree(d_in);
    if (d_meas) cudaFree(d_meas);
    if (d_out) cudaFree(d_out);
    if (d_status) cudaFree(d_status);

    if (!ok) return false;
    for (int s : h_status) if (s != 1) return false;

    output.swap(result);
    return true;
}

} // namespace kf::lkf::original
