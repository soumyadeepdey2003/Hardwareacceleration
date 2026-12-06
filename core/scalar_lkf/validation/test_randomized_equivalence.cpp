#include "test_support.hpp"

bool test_randomized_equivalence() {
    std::mt19937_64 rng(20261207);
    std::uniform_real_distribution<double> state(-100.0,100.0);
    std::uniform_real_distribution<double> variance(0.2,5.0);
    std::uniform_real_distribution<double> dt(0.001,0.2);

    for(int n=0;n<500;++n) {
        auto t=validation::fixture();
        auto p=validation::parameters();
        for(double& v:t.x) v=state(rng);
        for(int i=0;i<6;++i)
            t.P[i*6+i]=variance(rng);
        p.dt=dt(rng);
        p.acceleration_variance=0.01*variance(rng);
        p.measurement_variance=0.01*variance(rng);

        reference_lkf::Measurement z{
            state(rng),state(rng),state(rng)
        };
        auto a=reference_lkf::step(t,z,true,p);
        auto b=scalar_lkf::step(t,z,true,p);

        if(!a.success || !b.success ||
           !validation::compare(a.track,b.track,1e-8))
            return false;
    }
    return true;
}