#include <vector>
#include <cstddef>
#include <omp.h>

namespace lkf_ekf::lkf::upgraded {

struct Track {
    double x[6]{};
    double A[9]{};
    double C[9]{};
    double D[9]{};
};

void predict_parallel(
    std::vector<Track>& tracks,
    double dt)
{
    const long long count =
        static_cast<long long>(tracks.size());

    #pragma omp parallel for schedule(static)
    for (long long n = 0; n < count; ++n) {
        auto& t = tracks[static_cast<std::size_t>(n)];

        t.x[0] += dt * t.x[3];
        t.x[1] += dt * t.x[4];
        t.x[2] += dt * t.x[5];
    }
}

} // namespace lkf_ekf::lkf::upgraded
