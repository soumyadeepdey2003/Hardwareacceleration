#include "lkf/upgraded/lkf_upgraded.hpp"

namespace kf::lkf::upgraded {
bool update(const Track& input, const Measurement& measurement, const Parameters& params, Track& output) {
    State xp{};
    Covariance pp{};
    Innovation y{};
    InnovationCovariance s{};
    KalmanGain k{};
    State xc{};
    Covariance pc{};

    predict_state(input.state,params.dt,xp);
    predict_covariance(input.covariance,params.dt,params.acceleration_noise_std,pp);
    calculate_innovation(xp,measurement,y);
    calculate_innovation_covariance(pp,measurement,s);

    if(!calculate_kalman_gain(pp,s,k)) return false;

    correct_state(xp,y,k,xc);
    correct_covariance(pp,measurement,k,pc);

    output.state=xc;
    output.covariance=pc;
    return true;
}
}
