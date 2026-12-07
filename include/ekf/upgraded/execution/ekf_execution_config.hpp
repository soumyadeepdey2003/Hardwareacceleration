#pragma once

#include <cstddef>

namespace kf::ekf::upgraded::execution {

enum class ExecutionMode {
    Sequential,
    OpenMP
};

struct ExecutionConfig {
    ExecutionMode mode = ExecutionMode::Sequential;
    std::size_t minimum_parallel_tracks = 256;
    int thread_count = 0;
};

}
