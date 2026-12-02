#include "lkf/lkf_original_gpu.hpp"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

using namespace kf::lkf;
using Clock = std::chrono::steady_clock;

int main(int argc, char** argv) {
    int warmup=2, repetitions=7;
    std::string csv="benchmarks/results/original_lkf_gpu_batch.csv";
    for (int i=1; i<argc; ++i) {
        std::string a=argv[i];
        if (a=="--warmup" && i+1<argc) warmup=std::atoi(argv[++i]);
        else if (a=="--repetitions" && i+1<argc) repetitions=std::atoi(argv[++i]);
        else if (a=="--csv" && i+1<argc) csv=argv[++i];
        else { std::cerr<<"Unknown/incomplete argument: "<<a<<"\n"; return 2; }
    }
    if (warmup<0 || repetitions<1) return 2;
    if (!original_cuda_available()) {
        std::cerr<<"No CUDA device available\n";
        return 77;
    }

    std::ofstream out(csv);
    if (!out) { std::cerr<<"Cannot open CSV: "<<csv<<"\n"; return 1; }
    out<<"track_count,kernel_ms,end_to_end_ms,updates_per_second,repetitions\n";
    out<<std::setprecision(10);

    const std::vector<std::size_t> sizes{1,100,1000,10000,50000,100000};
    Parameters par;
    par.dt=0.1;
    par.acceleration_variance=0.25;

    for (std::size_t n : sizes) {
        std::vector<Track> tracks(n);
        std::vector<Measurement> measurements(n);
        for (std::size_t i=0;i<n;++i) {
            tracks[i].x={double(i)*0.001,1.0,-2.0,0.5,-0.2,0.1};
            for (int r=0;r<6;++r)
                for (int c=0;c<6;++c)
                    tracks[i].P[r*6+c]=(r==c)?1.0+0.01*r:0.001*(r+c+1);
            measurements[i].valid=true;
            measurements[i].z={double(i)*0.001+0.02,1.01,-1.99};
        }

        std::vector<Track> result;
        for (int w=0;w<warmup;++w)
            if (!original_batch_cuda(tracks,measurements,par,result,nullptr)) return 1;

        double kernel_sum=0.0, total_sum=0.0;
        for (int r=0;r<repetitions;++r) {
            double kernel_ms=0.0;
            const auto t0=Clock::now();
            if (!original_batch_cuda(tracks,measurements,par,result,&kernel_ms)) {
                std::cerr<<"GPU run failed for n="<<n<<"\n"; return 1;
            }
            const auto t1=Clock::now();
            const double total_ms=std::chrono::duration<double,std::milli>(t1-t0).count();
            kernel_sum+=kernel_ms;
            total_sum+=total_ms;
        }

        const double km=kernel_sum/repetitions;
        const double tm=total_sum/repetitions;
        const double ups=(tm>0.0)?(1000.0*double(n)/tm):0.0;
        out<<n<<","<<km<<","<<tm<<","<<ups<<","<<repetitions<<"\n";
        out.flush();
        std::cout<<"n="<<n<<" kernel_ms="<<km
                 <<" end_to_end_ms="<<tm<<" updates_per_second="<<ups<<"\n";
    }
    std::cout<<"GPU BENCHMARK COMPLETED\n";
    return 0;
}
