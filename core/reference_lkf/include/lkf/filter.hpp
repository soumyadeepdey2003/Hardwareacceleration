#pragma once
#include "types.hpp"

namespace reference_lkf {
Result step(const Track& input, const Measurement& measurement,
            bool measurement_valid, const Parameters& parameters);

bool batch(const Track* input, const Measurement* measurements,
           const bool* valid, Track* output, std::size_t count,
           const Parameters& parameters);
}