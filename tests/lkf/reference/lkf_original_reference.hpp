#ifndef KF_LKF_ORIGINAL_REFERENCE_HPP
#define KF_LKF_ORIGINAL_REFERENCE_HPP

#include "lkf/lkf_types.hpp"

namespace kf {
namespace lkf {
namespace reference {

// Independent, conventional full-matrix LKF implementation.
// This implementation is used only as a numerical test oracle.
bool reference_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& parameters
);

} // namespace reference
} // namespace lkf
} // namespace kf

#endif