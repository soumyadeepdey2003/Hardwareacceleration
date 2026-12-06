#include "scalar_lkf/scalar.hpp"

namespace scalar_lkf {

Result step(
    const Track& input,
    const Measurement& measurement,
    bool measurement_valid,
    const Parameters& parameters
) {
    Result result{};
    Track predicted{};

    if (!predict(input, parameters, predicted))
        return result;

    result.track = predicted;

    if (measurement_valid) {
        Track corrected{};

        if (!update(predicted, measurement, parameters, corrected))
            return Result{};

        result.track = corrected;
        result.measurement_used = true;
    }

    result.success = true;
    return result;
}

}