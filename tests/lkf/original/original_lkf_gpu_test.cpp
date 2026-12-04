#include "lkf/lkf_original.hpp"
#include "lkf/lkf_original_gpu.hpp"

#include <cmath>
#include <iostream>
#include <vector>

using namespace kf::lkf;

static bool close(double a, double b) {
    return std::abs(a-b) <= 2e-8 * (1.0 + std::max(std::abs(a),std::abs(b)));
}

int main() {
    if (!original_cuda_available()) {
        std::cout << "SKIP: no CUDA device available\n";
        return 77;
    }

    Parameters par;
    par.dt = 0.1;
    par.acceleration_variance = 0.25;

    const std::vector<std::size_t> sizes{1,2,4,8,16,32,64,128,1024};
    for (std::size_t n : sizes) {
        std::vector<Track> input(n), cpu(n), gpu;
        std::vector<Measurement> z(n);

        for (std::size_t i=0; i<n; ++i) {
            input[i].x = {double(i)*0.01, 1.0, -2.0, 0.5, -0.2, 0.1};
            for (int r=0; r<6; ++r)
                for (int c=0; c<6; ++c)
                    input[i].P[r*6+c] = (r==c) ? 1.0+0.01*r : 0.001*(r+c+1);
            z[i].valid = (i % 7 != 0);
            z[i].z = {double(i)*0.01+0.03, 1.02, -1.98};
        }

        cpu=input;
        for (std::size_t i=0; i<n; ++i)
            if (!original_sequential_step(cpu[i],z[i],par)) {
                std::cerr << "CPU reference failed at batch " << n << "\n";
                return 1;
            }

        double kernel_ms=0.0;
        if (!original_batch_cuda(input,z,par,gpu,&kernel_ms)) {
            std::cerr << "CUDA execution failed at batch " << n << "\n";
            return 1;
        }
        if (gpu.size()!=n) return 1;

        for (std::size_t i=0; i<n; ++i) {
            for (int j=0; j<6; ++j)
                if (!close(cpu[i].x[j],gpu[i].x[j])) {
                    std::cerr << "State mismatch: n="<<n<<" track="<<i<<" index="<<j<<"\n";
                    return 1;
                }
            for (int j=0; j<36; ++j)
                if (!close(cpu[i].P[j],gpu[i].P[j])) {
                    std::cerr << "Covariance mismatch: n="<<n<<" track="<<i<<" index="<<j<<"\n";
                    return 1;
                }
        }
        std::cout << "PASS batch="<<n<<" kernel_ms="<<kernel_ms<<"\n";
    }

    // Singular innovation covariance must fail without changing output.
    Parameters bad=par;
    bad.R.fill(0.0);
    bad.dt = 0.0;
    bad.acceleration_variance = 0.0;
    std::vector<Track> singular(1);
    std::vector<Measurement> sm(1);
    singular[0].P.fill(0.0);
    sm[0].valid=true;
    std::vector<Track> sentinel(1);
    sentinel[0].x[0]=12345.0;
    std::vector<Track> output=sentinel;
    double ms=0.0;
    if (original_batch_cuda(singular,sm,bad,output,&ms)) {
        std::cerr << "Expected singular-matrix rejection\n";
        return 1;
    }
    if (output.size()!=1 || output[0].x[0]!=12345.0) {
        std::cerr << "Output was modified after failed operation\n";
        return 1;
    }

    std::cout << "GPU VALIDATION PASSED\n";
    return 0;
}
