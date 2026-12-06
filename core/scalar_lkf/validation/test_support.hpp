#pragma once
#include "scalar_lkf/scalar.hpp"
#include "lkf/filter.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

namespace validation {
using namespace reference_lkf;

inline Track fixture() {
    Track t{};
    t.x = {1.0, 2.0, 3.0, 0.5, -0.25, 1.0};
    for (int i=0;i<6;++i) t.P[i*6+i]=1.0+0.1*i;
    return t;
}

inline Parameters parameters() {
    Parameters p{};
    p.dt=0.05;
    p.acceleration_variance=0.02;
    p.measurement_variance=0.15;
    return p;
}

inline Measurement measurement() {
    return {1.04,1.98,3.08};
}

inline bool close(double a,double b,double tol=1e-9) {
    return std::abs(a-b)<=tol*(1.0+std::max(std::abs(a),std::abs(b)));
}

inline bool same(const Track& a,const Track& b,double tol=1e-9) {
    for(int i=0;i<6;++i)
        if(!close(a.x[i],b.x[i],tol)) return false;
    for(int i=0;i<36;++i)
        if(!close(a.P[i],b.P[i],tol)) return false;
    return true;
}

inline bool compare(const Track& a,const Track& b,double tol=1e-9) {
    if(!same(a,b,tol)) {
        std::cerr<<"Numerical mismatch\n";
        return false;
    }
    return true;
}
}

bool test_prediction();
bool test_covariance_prediction();
bool test_covariance_symmetry();
bool test_measurement_correction();
bool test_prediction_only();
bool test_randomized_equivalence();
bool test_invalid_dt();
bool test_invalid_measurement_variance();
bool test_singular_innovation();
bool test_failure_preserves_output();