#include "ekf/upgraded/ekf_upgraded_gpu.hpp"
#include "ekf/upgraded/gpu/ekf_upgraded_gpu_stages.cuh"

#include <cuda_runtime.h>
#include <cmath>
#include <cstddef>
#include <vector>

namespace kf::ekf::upgraded {
namespace {

struct PersistentEkfBuffers {
    Track* d_in = nullptr;
    Measurement* d_meas = nullptr;
    Track* d_out = nullptr;
    int* d_status = nullptr;
    std::size_t capacity = 0;
    cudaEvent_t start = nullptr;
    cudaEvent_t stop = nullptr;
    std::vector<int> h_status;

    bool ensure(std::size_t n) {
        if (!start && cudaEventCreate(&start) != cudaSuccess) return false;
        if (!stop && cudaEventCreate(&stop) != cudaSuccess) return false;
        if (n <= capacity) return true;
        if (d_in) cudaFree(d_in);
        if (d_meas) cudaFree(d_meas);
        if (d_out) cudaFree(d_out);
        if (d_status) cudaFree(d_status);
        d_in = nullptr; d_meas = nullptr; d_out = nullptr; d_status = nullptr;
        capacity = 0;

        if (cudaMalloc(&d_in, n * sizeof(Track)) != cudaSuccess) return false;
        if (cudaMalloc(&d_meas, n * sizeof(Measurement)) != cudaSuccess) return false;
        if (cudaMalloc(&d_out, n * sizeof(Track)) != cudaSuccess) return false;
        if (cudaMalloc(&d_status, n * sizeof(int)) != cudaSuccess) return false;
        h_status.resize(n);
        capacity = n;
        return true;
    }

    ~PersistentEkfBuffers() {
        if (start) cudaEventDestroy(start);
        if (stop) cudaEventDestroy(stop);
        if (d_in) cudaFree(d_in);
        if (d_meas) cudaFree(d_meas);
        if (d_out) cudaFree(d_out);
        if (d_status) cudaFree(d_status);
    }
};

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

bool upgraded_batch_cuda_ptr(
    const Track* input,
    const Measurement* measurements,
    std::size_t n,
    const Parameters& parameters,
    Track* output,
    double* kernel_ms)
{
    if (kernel_ms) *kernel_ms = 0.0;
    if (n == 0 || !input || !measurements || !output || !upgraded_cuda_available())
        return false;
    if (!std::isfinite(parameters.dt) || parameters.dt < 0.0 ||
        !std::isfinite(parameters.acceleration_noise_std) || parameters.acceleration_noise_std < 0.0)
        return false;

    static thread_local PersistentEkfBuffers buf;
    if (!buf.ensure(n)) return false;

    const std::size_t track_bytes = n * sizeof(Track);
    const std::size_t meas_bytes = n * sizeof(Measurement);
    const std::size_t status_bytes = n * sizeof(int);

    if (cudaMemcpy(buf.d_in, input, track_bytes, cudaMemcpyHostToDevice) != cudaSuccess) return false;
    if (cudaMemcpy(buf.d_meas, measurements, meas_bytes, cudaMemcpyHostToDevice) != cudaSuccess) return false;
    if (cudaMemset(buf.d_status, 0, status_bytes) != cudaSuccess) return false;

    constexpr unsigned threads = 256;
    const unsigned blocks = static_cast<unsigned>((n + threads - 1) / threads);
    if (cudaEventRecord(buf.start) != cudaSuccess) return false;
    upgraded_ekf_batch_kernel<<<blocks, threads>>>(
        buf.d_in, buf.d_meas, buf.d_out, buf.d_status, n,
        parameters.dt, parameters.acceleration_noise_std);
    if (cudaGetLastError() != cudaSuccess) return false;
    if (cudaEventRecord(buf.stop) != cudaSuccess) return false;
    if (cudaEventSynchronize(buf.stop) != cudaSuccess) return false;

    if (kernel_ms) {
        float ms = 0.0f;
        if (cudaEventElapsedTime(&ms, buf.start, buf.stop) != cudaSuccess) return false;
        *kernel_ms = static_cast<double>(ms);
    }

    if (cudaMemcpy(output, buf.d_out, track_bytes, cudaMemcpyDeviceToHost) != cudaSuccess) return false;
    if (cudaMemcpy(buf.h_status.data(), buf.d_status, status_bytes, cudaMemcpyDeviceToHost) != cudaSuccess) return false;

    for (std::size_t i = 0; i < n; ++i) {
        if (buf.h_status[i] != 1) return false;
    }
    return true;
}

bool upgraded_batch_cuda(
    const std::vector<Track>& input,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::vector<Track>& output,
    double* kernel_ms)
{
    const std::size_t n = input.size();
    if (n == 0 || measurements.size() != n) return false;
    output.resize(n);
    return upgraded_batch_cuda_ptr(input.data(), measurements.data(), n, parameters, output.data(), kernel_ms);
}

} // namespace kf::ekf::upgraded
