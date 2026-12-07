#include "common/timing.hpp"

namespace kf::common {

double elapsed_ms_since(const Stopwatch& stopwatch) noexcept {
    return stopwatch.elapsed_milliseconds();
}

} // namespace kf::common
