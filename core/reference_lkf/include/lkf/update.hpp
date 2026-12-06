#pragma once
#include "types.hpp"

namespace reference_lkf {
bool update(const Track& predicted,
            const Measurement& measurement,
            const Parameters& parameters,
            Track& output);
}