#pragma once

#include "ekf/upgraded/ekf_upgraded_types.hpp"

namespace kf::ekf::upgraded {

struct Workspace {
    double dt2 = 0.0;
    double dt3 = 0.0;
    double dt4 = 0.0;

    double qxy = 0.0;
    double rxy = 0.0;
    double range = 0.0;

    double eta_xy = 0.0;
    double eta_range = 0.0;
    double eta_xy2 = 0.0;
    double eta_range2 = 0.0;
    double eta_range2xy = 0.0;

    State predicted_state{};
    Covariance predicted_covariance{};
    PredictedMeasurement measurement_prediction{};
    MeasurementJacobian jacobian{};
    Innovation innovation{};
    InnovationCovariance innovation_covariance{};
    KalmanGain gain{};
};

} // namespace kf::ekf::upgraded
