#include "lkf/upgraded/lkf_upgraded.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace kf::lkf::upgraded {

bool upgraded_parallel_step(
    const Track* input_tracks,
    const Measurement* measurements,
    std::size_t count,
    const Parameters& params,
    Track* output_tracks)
{
    if (count == 0)
        return true;

    if (!input_tracks || !measurements || !output_tracks)
        return false;

    if (!std::isfinite(params.dt) || params.dt < 0.0 ||
        !std::isfinite(params.acceleration_noise_std) || params.acceleration_noise_std < 0.0)
        return false;

    std::vector<Track> staged(count);
    std::vector<unsigned char> success(count, 0);

    #pragma omp parallel for schedule(static)
    for (std::ptrdiff_t i = 0; i < static_cast<std::ptrdiff_t>(count); ++i) {
        const std::size_t idx = static_cast<std::size_t>(i);
        Track out{};
        if (update(input_tracks[idx], measurements[idx], params, out)) {
            staged[idx] = out;
            success[idx] = 1;
        }
    }

    for (unsigned char ok : success) {
        if (ok == 0)
            return false;
    }

    std::copy(staged.begin(), staged.end(), output_tracks);
    return true;
}

} // namespace kf::lkf::upgraded
