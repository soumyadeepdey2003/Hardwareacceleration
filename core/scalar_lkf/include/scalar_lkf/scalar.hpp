#pragma once

#include "lkf/types.hpp"

namespace scalar_lkf {

using reference_lkf::Track;
using reference_lkf::Measurement;
using reference_lkf::Parameters;
using reference_lkf::Result;

bool predict(
    const Track& input,
    const Parameters& parameters,
    Track& output
);

bool update(
    const Track& predicted,
    const Measurement& measurement,
    const Parameters& parameters,
    Track& output
);

Result step(
    const Track& input,
    const Measurement& measurement,
    bool measurement_valid,
    const Parameters& parameters
);

}