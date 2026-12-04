#pragma once

#include "ekf/ekf_types.hpp"

namespace kf::ekf::upgraded {

struct Workspace {
    EkfState predicted_state{};
    EkfCovariance predicted_covariance{};
    EkfMeasurementPrediction measurement_prediction{};
    EkfMeasurementJacobian jacobian{};
    EkfInnovation innovation{};
    EkfInnovationCovariance innovation_covariance{};
    EkfKalmanGain gain{};
};

}
