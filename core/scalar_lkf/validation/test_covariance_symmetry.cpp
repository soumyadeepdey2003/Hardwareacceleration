#include "test_support.hpp"
bool test_covariance_symmetry() {
    auto t=validation::fixture();
    auto p=validation::parameters();
    auto z=validation::measurement();
    auto r=scalar_lkf::step(t,z,true,p);
    if(!r.success) return false;
    for(int i=0;i<6;++i)
        for(int j=0;j<6;++j)
            if(!validation::close(r.track.P[i*6+j],
                                  r.track.P[j*6+i],1e-8))
                return false;
    return true;
}