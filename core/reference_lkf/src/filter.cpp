#include "lkf/filter.hpp"
#include "lkf/predict.hpp"
#include "lkf/update.hpp"
#include "lkf/matrix.hpp"

namespace reference_lkf {
Result step(const Track& input, const Measurement& z,
            bool valid, const Parameters& p) {
    Result result{};
    Track predicted{};

    if (!predict(input, p, predicted)) return result;

    result.track = predicted;

    if (valid) {
        Track corrected{};
        if (!update(predicted, z, p, corrected)) return Result{};
        result.track = corrected;
        result.measurement_used = true;
    }

    result.success = true;
    return result;
}

bool batch(const Track* input, const Measurement* z,
           const bool* valid, Track* output, std::size_t count,
           const Parameters& p) {
    if (count && (!input || !z || !valid || !output))
        return false;

    // Transactional: output is changed only after all tracks succeed.
    auto temporary = new Track[count];

    for (std::size_t i = 0; i < count; ++i) {
        Result r = step(input[i], z[i], valid[i], p);
        if (!r.success) {
            delete[] temporary;
            return false;
        }
        temporary[i] = r.track;
    }

    for (std::size_t i = 0; i < count; ++i)
        output[i] = temporary[i];

    delete[] temporary;
    return true;
}
}