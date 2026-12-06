#include <cmath>
#include <cstddef>

namespace lkf_ekf::common {

struct BenchmarkRecord {
    std::size_t tracks = 0;
    double cpu_ms = 0.0;
    double gpu_kernel_ms = 0.0;
    double gpu_end_to_end_ms = 0.0;
};

bool valid_record(const BenchmarkRecord& r)
{
    return r.tracks > 0 &&
           std::isfinite(r.cpu_ms) &&
           std::isfinite(r.gpu_kernel_ms) &&
           std::isfinite(r.gpu_end_to_end_ms) &&
           r.cpu_ms > 0.0 &&
           r.gpu_kernel_ms > 0.0 &&
           r.gpu_end_to_end_ms > 0.0;
}

} // namespace lkf_ekf::common
