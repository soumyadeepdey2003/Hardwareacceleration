#include "lkf/upgraded/steps/step_04_innovation_covariance.hpp"
namespace kf::lkf::upgraded {
void calculate_innovation_covariance(const Covariance& p, const Measurement& z, InnovationCovariance& s) {
    for(int i=0;i<9;++i) s.S[i]=p.A[i]+z.R[i];
}
}
