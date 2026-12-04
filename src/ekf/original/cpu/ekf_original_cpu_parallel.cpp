#include "ekf/original/ekf_original.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace kf::ekf::original {

bool original_parallel_step(
    const EkfTrack* input_tracks,
    const EkfMeasurement* measurements,
    std::size_t count,
    double dt,
    double acceleration_noise_std,
    EkfTrack* output_tracks)
{
    if (count == 0)
        return true;

    if (!input_tracks || !measurements || !output_tracks)
        return false;

    // Stage all outputs privately. Caller output is committed only
    // after every independent track has completed successfully.
    std::vector<EkfTrack> staged(input_tracks, input_tracks + count);
    std::vector<unsigned char> success(count, 0);

    #pragma omp parallel for schedule(static)
    for (std::ptrdiff_t i = 0;
         i < static_cast<std::ptrdiff_t>(count);
         ++i)
    {
        EkfTrack local = staged[static_cast<std::size_t>(i)];

        const bool completed = original_sequential_step(
            local,
            measurements[i],
            dt,
            acceleration_noise_std
        );

        if (completed) {
            staged[static_cast<std::size_t>(i)] = local;
            success[static_cast<std::size_t>(i)] = 1;
        }
    }

    for (unsigned char value : success) {
        if (value == 0)
            return false;
    }

    std::copy(
        staged.begin(),
        staged.end(),
        output_tracks
    );

    return true;
}

} // namespace kf::ekf::original
