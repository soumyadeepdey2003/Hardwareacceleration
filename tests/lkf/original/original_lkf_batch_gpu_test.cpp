#include "lkf/lkf_original.hpp"
#include "lkf/lkf_original_gpu.hpp"
#include <vector>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <algorithm>

using namespace kf::lkf;

static void check(bool v,const char* m) {
    if(!v) throw std::runtime_error(m);
}

static Track make_track(int n) {
    Track t{};
    for(int i=0;i<6;++i) {
        t.x[i]=0.1*n+0.03*i;
        for(int j=0;j<6;++j)
            t.P[i*6+j]=(i==j)?1.5+0.1*i:0.0005*(1+i+j);
    }
    return t;
}

static bool close(double a,double b) {
    return std::abs(a-b)<=1e-9+1e-8*std::max(std::abs(a),std::abs(b));
}

int main() {
    try {
        if(!original_cuda_available()) {
            std::cout<<"SKIP: CUDA device unavailable\n";
            return 77;
        }

        Parameters p;
        p.dt=0.02;
        p.acceleration_variance=0.15;
        p.R={0.5,0.01,0.005,0.01,0.6,0.008,0.005,0.008,0.7};

        for(std::size_t count: {1u,2u,8u,32u,128u,1024u}) {
            std::vector<Track> initial(count);
            std::vector<Measurement> measurements(count);

            for(std::size_t i=0;i<count;++i) {
                initial[i]=make_track(static_cast<int>(i));
                measurements[i].valid=(i%7)!=0;
                measurements[i].z={0.2+0.001*i,0.4+0.002*i,0.6+0.003*i};
            }

            auto expected=initial;
            for(std::size_t i=0;i<count;++i)
                check(original_sequential_step(expected[i],measurements[i],p),
                      "CPU reference failed");

            std::vector<Track> actual;
            check(original_batch_cuda(initial,measurements,actual,p),
                  "CUDA batch failed");
            check(actual.size()==count,"Output size mismatch");

            for(std::size_t i=0;i<count;++i) {
                for(int j=0;j<6;++j)
                    check(close(expected[i].x[j],actual[i].x[j]),
                          "State mismatch");
                for(int j=0;j<36;++j)
                    check(close(expected[i].P[j],actual[i].P[j]),
                          "Covariance mismatch");
            }
            std::cout<<"PASS tracks="<<count<<"\n";
        }

        std::cout<<"ALL CUDA EQUIVALENCE TESTS PASSED\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL: "<<e.what()<<"\n";
        return 1;
    }
}
