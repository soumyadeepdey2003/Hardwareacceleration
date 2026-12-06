#include <vector>
#include <omp.h>

namespace lkf_ekf::ekf::upgraded {

struct ParallelScalarTrack {
    double x[6]{};
};

void predict_parallel(
    std::vector<ParallelScalarTrack>& tracks,
    double dt)
{
    const long long count =
        static_cast<long long>(tracks.size());

    #pragma omp parallel for schedule(static)
    for (long long i = 0; i < count; ++i) {
        auto& x = tracks[static_cast<std::size_t>(i)].x;

        x[0] += dt * x[3];
        x[1] += dt * x[4];
        x[2] += dt * x[5];
    }
}

} // namespace lkf_ekf::ekf::upgraded
