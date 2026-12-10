#ifndef KF_LKF_ORIGINAL_HPP
#define KF_LKF_ORIGINAL_HPP

#include "lkf/lkf_types.hpp"

#include <cstddef>

namespace kf {
namespace lkf {

// Conventional LKF, executed sequentially.
// Uses the standard matrix-form Kalman filter equations.
struct Track { State state{}; Covariance covariance{}; };
using Parameters = FilterParameters;

bool original_sequential_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& parameters);

// The same conventional LKF equations, represented as scalar arithmetic
// operations connected by explicit data dependencies in OperationDAG.
bool original_parallel_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& parameters,
    std::size_t worker_count = 0);

} // namespace lkf
} // namespace kf

#endif