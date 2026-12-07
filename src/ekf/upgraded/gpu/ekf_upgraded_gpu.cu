#include "ekf/upgraded/ekf_upgraded_gpu.hpp"
#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"

#include <cuda_runtime.h>
#include <cmath>
#include <cstddef>
#include <vector>

namespace kf::ekf::upgraded {
namespace {

__global__ void upgraded_ekf_batch_kernel(
    const Track* input_tracks,
    const Measurement* measurements,
    Track* output_tracks,
    int* status,
    std::size_t count,
    double dt,
    double acceleration_noise_std)
{
    const std::size_t n = static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
    if (n >= count) return;

    gpu_detail::UpgradedEkfGpuWorkspace w{};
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

    for (int i = 0; i < 6; ++i) w.input_x[i] = in_x[i];
    for (int i = 0; i < 9; ++i) {
        w.input_A[i] = in_A[i];
        w.input_C[i] = in_C[i];
        w.input_D[i] = in_D[i];
        w.measurement_R[i] = meas_R[i];
    }
    for (int i = 0; i < 3; ++i) w.measurement_z[i] = meas_z[i];

    if (!gpu_detail::upgraded_ekf_gpu_stage_01_state_prediction(&w)) { status[n] = 0; return; }
    if (!gpu_detail::upgraded_ekf_gpu_stage_02_covariance_prediction(&w)) { status[n] = 0; return; }

    if (w.measurement_valid == 0) {
        for (int i = 0; i < 6; ++i) out_x[i] = w.predicted_x[i];
        for (int i = 0; i < 9; ++i) {
            out_A[i] = w.predicted_A[i];
            out_C[i] = w.predicted_C[i];
            out_D[i] = w.predicted_D[i];
        }
        status[n] = 1;
        return;
    }

    if (!gpu_detail::upgraded_ekf_gpu_stage_03_measurement_prediction(&w)) { status[n] = 0; return; }
    if (!gpu_detail::upgraded_ekf_gpu_stage_04_measurement_jacobian(&w)) { status[n] = 0; return; }
    if (!gpu_detail::upgraded_ekf_gpu_stage_05_innovation_calculation(&w)) { status[n] = 0; return; }
    if (!gpu_detail::upgraded_ekf_gpu_stage_06_innovation_covariance(&w)) { status[n] = 0; return; }
    if (!gpu_detail::upgraded_ekf_gpu_stage_07_kalman_gain(&w)) { status[n] = 0; return; }
    if (!gpu_detail::upgraded_ekf_gpu_stage_08_state_correction(&w)) { status[n] = 0; return; }
    if (!gpu_detail::upgraded_ekf_gpu_stage_09_joseph_covariance_correction(&w)) { status[n] = 0; return; }

    for (int i = 0; i < 6; ++i) out_x[i] = w.corrected_x[i];
    for (int i = 0; i < 9; ++i) {
        out_A[i] = w.corrected_A[i];
        out_C[i] = w.corrected_C[i];
        out_D[i] = w.corrected_D[i];
    }

    status[n] = 1;
}

} // namespace

bool upgraded_cuda_available() noexcept {
    int count = 0;
    return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
}

bool upgraded_batch_cuda(
    const std::vector<Track>& input,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::vector<Track>& output,
    double* kernel_ms)
{
    if (kernel_ms) *kernel_ms = 0.0;
    const std::size_t n = input.size();
    if (n == 0 || measurements.size() != n || !upgraded_cuda_available()) return false;
    if (!std::isfinite(parameters.dt) || parameters.dt < 0.0 ||
        !std::isfinite(parameters.acceleration_noise_std) || parameters.acceleration_noise_std < 0.0)
        return false;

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

    if (ok && (cudaEventCreate(&start) != cudaSuccess || cudaEventCreate(&stop) != cudaSuccess)) ok = false;

    if (ok) {
        constexpr unsigned threads = 128;
        const unsigned blocks = static_cast<unsigned>((n + threads - 1) / threads);
        if (cudaEventRecord(start) != cudaSuccess) ok = false;
        if (ok) {
            upgraded_ekf_batch_kernel<<<blocks, threads>>>(
                d_in, d_meas, d_out, d_status, n,
                parameters.dt, parameters.acceleration_noise_std);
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

} // namespace kf::ekf::upgraded
