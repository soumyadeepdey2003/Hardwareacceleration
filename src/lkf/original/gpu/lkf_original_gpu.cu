#include "lkf/lkf_original_gpu.hpp"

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

    double x[6], P[36], F[36], FP[36], Pp[36];
    double xp[6], S[9], invS[9], K[18];
    double A[36], AP[36], Pnew[36];

    for (int i = 0; i < 6; ++i) {
        x[i] = input_x[n * 6 + i];
        if (!finite_value(x[i])) { status[n] = 0; return; }
    }
    for (int i = 0; i < 36; ++i) {
        P[i] = input_p[n * 36 + i];
        if (!finite_value(P[i])) { status[n] = 0; return; }
    }

    if (!finite_value(dt) || !finite_value(q) || dt < 0.0 || q < 0.0) {
        status[n] = 0; return;
    }
    for (int i = 0; i < 9; ++i) {
        if (!finite_value(R[i])) { status[n] = 0; return; }
    }

    // Constant-velocity transition matrix.
    for (int i = 0; i < 36; ++i) F[i] = 0.0;
    for (int i = 0; i < 6; ++i) F[i * 6 + i] = 1.0;
    for (int i = 0; i < 3; ++i) F[i * 6 + i + 3] = dt;

    // x^- = F x.
    for (int i = 0; i < 3; ++i) xp[i] = x[i] + dt * x[i + 3];
    for (int i = 3; i < 6; ++i) xp[i] = x[i];

    // P^- = F P F^T.
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 6; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 6; ++k)
                sum += F[i * 6 + k] * P[k * 6 + j];
            FP[i * 6 + j] = sum;
        }
    }
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 6; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 6; ++k)
                sum += FP[i * 6 + k] * F[j * 6 + k];
            Pp[i * 6 + j] = sum;
        }
    }

    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt2 * dt2;
    const double qpp = q * dt4 / 4.0;
    const double qpv = q * dt3 / 2.0;
    const double qvv = q * dt2;

    for (int i = 0; i < 3; ++i) {
        Pp[i * 6 + i] += qpp;
        Pp[i * 6 + i + 3] += qpv;
        Pp[(i + 3) * 6 + i] += qpv;
        Pp[(i + 3) * 6 + i + 3] += qvv;
    }

    // Missing observation: prediction-only update.
    if (input_valid[n] == 0) {
        for (int i = 0; i < 6; ++i) output_x[n * 6 + i] = xp[i];
        for (int i = 0; i < 36; ++i) output_p[n * 36 + i] = Pp[i];
        for (int i = 0; i < 6; ++i)
            if (!finite_value(xp[i])) { status[n] = 0; return; }
        for (int i = 0; i < 36; ++i)
            if (!finite_value(Pp[i])) { status[n] = 0; return; }
        status[n] = 1;
        return;
    }

    // S = H P^- H^T + R, with H = [I3 0].
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            S[i * 3 + j] = Pp[i * 6 + j] + R[i * 3 + j];

    const double a=S[0], b=S[1], c=S[2];
    const double d=S[3], e=S[4], f=S[5];
    const double g=S[6], h=S[7], t=S[8];

    const double det =
        a*(e*t-f*h) - b*(d*t-f*g) + c*(d*h-e*g);

    if (!finite_value(det) || det == 0.0) { status[n] = 0; return; }

    const double r = 1.0 / det;
    invS[0]=(e*t-f*h)*r; invS[1]=(c*h-b*t)*r; invS[2]=(b*f-c*e)*r;
    invS[3]=(f*g-d*t)*r; invS[4]=(a*t-c*g)*r; invS[5]=(c*d-a*f)*r;
    invS[6]=(d*h-e*g)*r; invS[7]=(b*g-a*h)*r; invS[8]=(a*e-b*d)*r;

    // K = P^- H^T S^-1.
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k)
                sum += Pp[i * 6 + k] * invS[k * 3 + j];
            K[i * 3 + j] = sum;
        }
    }

    double innovation[3];
    for (int i = 0; i < 3; ++i) {
        const double z = input_z[n * 3 + i];
        if (!finite_value(z)) { status[n] = 0; return; }
        innovation[i] = z - xp[i];
    }

    double xc[6];
    for (int i = 0; i < 6; ++i) {
        double sum = 0.0;
        for (int j = 0; j < 3; ++j) sum += K[i * 3 + j] * innovation[j];
        xc[i] = xp[i] + sum;
    }

    // Joseph form: P = (I-KH)P^-(I-KH)^T + K R K^T.
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 6; ++j) {
            const double kh = (j < 3) ? K[i * 3 + j] : 0.0;
            A[i * 6 + j] = (i == j ? 1.0 : 0.0) - kh;
        }
    }

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 6; ++k) sum += A[i * 6 + k] * Pp[k * 6 + j];
            AP[i * 6 + j] = sum;
        }

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 6; ++k) sum += AP[i * 6 + k] * A[j * 6 + k];
            Pnew[i * 6 + j] = sum;
        }

    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k)
                for (int m = 0; m < 3; ++m)
                    sum += K[i * 3 + k] * R[k * 3 + m] * K[j * 3 + m];
            Pnew[i * 6 + j] += sum;
        }

    for (int i = 0; i < 6; ++i) {
        if (!finite_value(xc[i])) { status[n] = 0; return; }
        output_x[n * 6 + i] = xc[i];
    }
    for (int i = 0; i < 36; ++i) {
        if (!finite_value(Pnew[i])) { status[n] = 0; return; }
        output_p[n * 36 + i] = Pnew[i];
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
