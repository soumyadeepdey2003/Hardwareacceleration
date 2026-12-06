#include "lkf/upgraded/steps/step_05_kalman_gain.hpp"
#include "lkf/upgraded/detail/matrix3.hpp"
namespace kf::lkf::upgraded {
bool calculate_kalman_gain(const Covariance& p, const InnovationCovariance& s, KalmanGain& k) {
    Mat3 invS{};
    if(!detail::inverse(s.S,invS)) return false;

    const Mat3 upper=detail::multiply(p.A,invS);
    const Mat3 lower=detail::multiply(detail::transpose(p.C),invS);

    for(int r=0;r<3;++r) for(int c=0;c<3;++c) {
        k.value[3*r+c]=upper[3*r+c];
        k.value[9+3*r+c]=lower[3*r+c];
    }
    return true;
}
}
