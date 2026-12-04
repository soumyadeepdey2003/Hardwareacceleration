#include "lkf/lkf_original_gpu.hpp"
#include "lkf/original/gpu/lkf_original_gpu_stages.cuh"

#include <cuda_runtime.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace kf {
namespace lkf {
namespace {

__device__ bool finite_value(double x) {
    return isfinite(x);
}

__global__ void original_lkf_kernel(
    const double* input_x,
    const double* input_p,
    const double* input_z,
    const int* input_valid,
    double* output_x,
    double* output_p,
    int* status,
    int count,
    double dt,
    double q,
    const double* R)
{
    const int n = blockIdx.x * blockDim.x + threadIdx.x;
    if (n >= count) return;

    gpu_detail::OriginalLkfGpuWorkspace workspace{};

    workspace.dt = dt;
    workspace.acceleration_variance = q;
    workspace.measurement_valid = input_valid[n];

    for (int i = 0; i < 6; ++i) {
        workspace.input_x[i] = input_x[n * 6 + i];
    }

    for (int i = 0; i < 36; ++i) {
        workspace.input_P[i] = input_p[n * 36 + i];
    }

    for (int i = 0; i < 3; ++i) {
        workspace.measurement_z[i] = input_z[n * 3 + i];
    }

    for (int i = 0; i < 9; ++i) {
        workspace.measurement_R[i] = R[i];

        if (!gpu_detail::gpu_finite(R[i])) {
            status[n] = 0;
            return;
        }
    }

    // Stage 1: State prediction.
    if (!gpu_detail::original_lkf_gpu_stage_01_state_prediction(
            &workspace)) {
        status[n] = 0;
        return;
    }

    // Stage 2: Covariance prediction.
    if (!gpu_detail::original_lkf_gpu_stage_02_covariance_prediction(
            &workspace)) {
        status[n] = 0;
        return;
    }

    // Missing measurement: prediction-only update.
    if (workspace.measurement_valid == 0) {
        for (int i = 0; i < 6; ++i) {
            output_x[n * 6 + i] = workspace.predicted_x[i];
        }

        for (int i = 0; i < 36; ++i) {
            output_p[n * 36 + i] = workspace.predicted_P[i];
        }

        status[n] = 1;
        return;
    }

    // Stage 3: Innovation calculation.
    if (!gpu_detail::original_lkf_gpu_stage_03_innovation_calculation(
            &workspace)) {
        status[n] = 0;
        return;
    }

    // Stage 4: Innovation covariance.
    if (!gpu_detail::original_lkf_gpu_stage_04_innovation_covariance(
            &workspace)) {
        status[n] = 0;
        return;
    }

    // Stage 5: Conventional Kalman gain.
    if (!gpu_detail::original_lkf_gpu_stage_05_kalman_gain(
            &workspace)) {
        status[n] = 0;
        return;
    }

    // Stage 6: State correction.
    if (!gpu_detail::original_lkf_gpu_stage_06_state_correction(
            &workspace)) {
        status[n] = 0;
        return;
    }

    // Stage 7: Joseph covariance correction.
    if (!gpu_detail::original_lkf_gpu_stage_07_joseph_covariance_correction(
            &workspace)) {
        status[n] = 0;
        return;
    }

    // Commit this track's output only after all stages succeed.
    for (int i = 0; i < 6; ++i) {
        output_x[n * 6 + i] = workspace.corrected_x[i];
    }

    for (int i = 0; i < 36; ++i) {
        output_p[n * 36 + i] = workspace.corrected_P[i];
    }

    status[n] = 1;
}

bool cuda_ok(cudaError_t e) { return e == cudaSuccess; }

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

    if (!std::isfinite(parameters.dt) ||
        !std::isfinite(parameters.acceleration_variance) ||
        parameters.dt < 0.0 || parameters.acceleration_variance < 0.0)
        return false;

    std::vector<double> hx(n*6), hp(n*36), hz(n*3);
    std::vector<int> hv(n), hs(n, 0);
    std::vector<double> ox(n*6), op(n*36);

    for (std::size_t i=0; i<n; ++i) {
        for (int j=0; j<6; ++j) hx[i*6+j]=input[i].x[j];
        for (int j=0; j<36; ++j) hp[i*36+j]=input[i].P[j];
        for (int j=0; j<3; ++j) hz[i*3+j]=measurements[i].z[j];
        hv[i]=measurements[i].valid ? 1 : 0;
    }

    double *dx=nullptr, *dp=nullptr, *dz=nullptr, *dox=nullptr, *dop=nullptr, *dR=nullptr;
    int *dv=nullptr, *ds=nullptr;
    cudaEvent_t start=nullptr, stop=nullptr;
    bool ok = true;
    const std::size_t bx=n*6*sizeof(double), bp=n*36*sizeof(double);
    const std::size_t bz=n*3*sizeof(double), bv=n*sizeof(int);

#define ALLOC(ptr, bytes) do { if (ok && !cuda_ok(cudaMalloc(&(ptr),(bytes)))) ok=false; } while(0)
#define COPY(dst, src, bytes, kind) do { if (ok && !cuda_ok(cudaMemcpy((dst),(src),(bytes),(kind)))) ok=false; } while(0)

    ALLOC(dx,bx); ALLOC(dp,bp); ALLOC(dz,bz); ALLOC(dv,bv);
    ALLOC(dox,bx); ALLOC(dop,bp); ALLOC(ds,bv); ALLOC(dR,9*sizeof(double));

    COPY(dx,hx.data(),bx,cudaMemcpyHostToDevice);
    COPY(dp,hp.data(),bp,cudaMemcpyHostToDevice);
    COPY(dz,hz.data(),bz,cudaMemcpyHostToDevice);
    COPY(dv,hv.data(),bv,cudaMemcpyHostToDevice);
    COPY(dR,parameters.R.data(),9*sizeof(double),cudaMemcpyHostToDevice);

    if (ok && (!cuda_ok(cudaEventCreate(&start)) || !cuda_ok(cudaEventCreate(&stop))))
        ok=false;

    if (ok) {
        const int threads=128;
        const int blocks=static_cast<int>((n+threads-1)/threads);
        if (!cuda_ok(cudaEventRecord(start))) ok=false;
        if (ok) {
            original_lkf_kernel<<<blocks,threads>>>(
                dx,dp,dz,dv,dox,dop,ds,static_cast<int>(n),
                parameters.dt,parameters.acceleration_variance,dR);
            if (!cuda_ok(cudaGetLastError())) ok=false;
        }
        if (ok && !cuda_ok(cudaEventRecord(stop))) ok=false;
        if (ok && !cuda_ok(cudaEventSynchronize(stop))) ok=false;
        if (ok && kernel_ms) {
            float ms=0.0f;
            if (!cuda_ok(cudaEventElapsedTime(&ms,start,stop))) ok=false;
            else *kernel_ms=static_cast<double>(ms);
        }
    }

    if (ok) {
        COPY(ox.data(),dox,bx,cudaMemcpyDeviceToHost);
        COPY(op.data(),dop,bp,cudaMemcpyDeviceToHost);
        COPY(hs.data(),ds,bv,cudaMemcpyDeviceToHost);
    }

    if (start) cudaEventDestroy(start);
    if (stop) cudaEventDestroy(stop);
    if (dx) cudaFree(dx); if (dp) cudaFree(dp); if (dz) cudaFree(dz);
    if (dv) cudaFree(dv); if (dox) cudaFree(dox); if (dop) cudaFree(dop);
    if (ds) cudaFree(ds); if (dR) cudaFree(dR);

#undef ALLOC
#undef COPY

    if (!ok) return false;
    for (int s : hs) if (s != 1) return false;

    std::vector<Track> result(n);
    for (std::size_t i=0; i<n; ++i) {
        for (int j=0; j<6; ++j) result[i].x[j]=ox[i*6+j];
        for (int j=0; j<36; ++j) result[i].P[j]=op[i*36+j];
    }
    output.swap(result);
    return true;
}

} // namespace lkf
} // namespace kf
