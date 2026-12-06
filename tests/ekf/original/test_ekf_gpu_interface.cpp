#include "ekf/original/ekf_original_gpu.hpp"
#include <type_traits>

static_assert(
    std::is_default_constructible_v<
        kf::ekf::original::GpuBatchOptions>);

int main() {
    kf::ekf::original::GpuBatchOptions options{};
    return options.dt == 0.0 ? 0 : 1;
}
