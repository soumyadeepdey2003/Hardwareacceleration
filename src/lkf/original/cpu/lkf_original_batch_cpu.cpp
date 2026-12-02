#include "lkf/lkf_batch_cpu.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace kf {
namespace lkf {
namespace {

bool execute_batch(
    std::vector<Track>& tracks,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    bool parallel,
    std::size_t worker_count)
{
    if (tracks.size() != measurements.size()) {
        return false;
    }

    if (tracks.empty()) {
        return true;
    }

    // Work on a candidate copy. The caller's batch is committed
    // only when every individual track update succeeds.
    std::vector<Track> candidate = tracks;
    std::vector<unsigned char> succeeded(candidate.size(), 0);

    const std::size_t count = candidate.size();

#ifdef _OPENMP
    if (parallel) {
        std::size_t requested = worker_count;

        if (requested == 0) {
            requested = static_cast<std::size_t>(omp_get_max_threads());
        }

        requested = std::max<std::size_t>(1, requested);
        requested = std::min(requested, count);

        const std::size_t max_int =
            static_cast<std::size_t>((std::numeric_limits<int>::max)());

        requested = std::min(requested, max_int);
        const int thread_count = static_cast<int>(requested);

        const std::ptrdiff_t signed_count =
            static_cast<std::ptrdiff_t>(count);

        #pragma omp parallel for schedule(static) num_threads(thread_count)
        for (std::ptrdiff_t i = 0; i < signed_count; ++i) {
            const std::size_t index = static_cast<std::size_t>(i);

            succeeded[index] =
                original_sequential_step(
                    candidate[index],
                    measurements[index],
                    parameters
                ) ? 1 : 0;
        }
    }
    else
#endif
    {
        (void)worker_count;

        for (std::size_t i = 0; i < count; ++i) {
            succeeded[i] =
                original_sequential_step(
                    candidate[i],
                    measurements[i],
                    parameters
                ) ? 1 : 0;
        }
    }

    const bool all_succeeded =
        std::all_of(
            succeeded.begin(),
            succeeded.end(),
            [](unsigned char value) {
                return value != 0;
            }
        );

    if (!all_succeeded) {
        return false;
    }

    tracks.swap(candidate);
    return true;
}

} // namespace

bool original_batch_sequential(
    std::vector<Track>& tracks,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters)
{
    return execute_batch(
        tracks,
        measurements,
        parameters,
        false,
        1
    );
}

bool original_batch_openmp(
    std::vector<Track>& tracks,
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::size_t worker_count)
{
    return execute_batch(
        tracks,
        measurements,
        parameters,
        true,
        worker_count
    );
}

bool original_batch_openmp_available() noexcept
{
#ifdef _OPENMP
    return true;
#else
    return false;
#endif
}

} // namespace lkf
} // namespace kf