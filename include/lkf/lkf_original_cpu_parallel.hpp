#pragma once

#include "lkf/lkf_types.hpp"

#include <cstddef>
#include <vector>

namespace kf::lkf::original::cpu::parallel {

// Each track is independent. Every track executes its own
// mathematical stages in the same order as the sequential API.

// Returns false for mismatched input/output dimensions or
// if any individual calculation fails.
// Output is unchanged on failure.

bool predict_state_batch(
    const std::vector<State>& previous,
    double dt,
    std::vector<State>& predicted,
    std::size_t worker_count = 0
);

bool predict_covariance_batch(
    const std::vector<Covariance>& previous,
    const FilterParameters& parameters,
    std::vector<Covariance>& predicted,
    std::size_t worker_count = 0
);

bool calculate_innovation_batch(
    const std::vector<State>& predicted,
    const std::vector<Measurement>& measurements,
    std::vector<Innovation>& innovations,
    std::size_t worker_count = 0
);

} // namespace kf::lkf::original::cpu::parallel