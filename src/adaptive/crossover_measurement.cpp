#include <vector>
#include <limits>
#include <cmath>

namespace lkf_ekf::adaptive {

struct Timing {
    double cpu_ms = 0.0;
    double gpu_kernel_ms = 0.0;
    double gpu_end_to_end_ms = 0.0;
};

enum class Backend {
    CPU,
    GPU
};

Backend select_backend(const Timing& t)
{
    if (!std::isfinite(t.cpu_ms) ||
        !std::isfinite(t.gpu_end_to_end_ms) ||
        t.cpu_ms <= 0.0 ||
        t.gpu_end_to_end_ms <= 0.0)
        return Backend::CPU;

    return t.cpu_ms <= t.gpu_end_to_end_ms
        ? Backend::CPU
        : Backend::GPU;
}

} // namespace lkf_ekf::adaptive
