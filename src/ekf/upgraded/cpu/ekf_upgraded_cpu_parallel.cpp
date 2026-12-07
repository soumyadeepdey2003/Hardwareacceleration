#include "ekf/upgraded/ekf_upgraded.hpp"

#include <cstddef>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace kf::ekf::upgraded {

bool upgraded_parallel_step(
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

    std::vector<unsigned char> success(count, 0);

    #ifdef _OPENMP
    #pragma omp parallel for schedule(static)
    #endif
    for (long long i = 0;
         i < static_cast<long long>(count);
         ++i)
    {
        EkfTrack local = input_tracks[i];

        success[static_cast<std::size_t>(i)] =
            upgraded_sequential_step(
                local,
                measurements[i],
                dt,
                acceleration_noise_std
            ) ? 1 : 0;

        if (success[static_cast<std::size_t>(i)])
            output_tracks[i] = local;
    }

    for (std::size_t i = 0; i < count; ++i)
        if (!success[i])
            return false;

    return true;
}

}
