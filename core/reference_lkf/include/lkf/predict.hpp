#pragma once
#include "types.hpp"

namespace reference_lkf {
bool predict(const Track& input, const Parameters& parameters,
             Track& output);
}