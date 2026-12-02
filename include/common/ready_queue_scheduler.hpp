#pragma once

#include <cstddef>
#include <functional>
#include <vector>

namespace opdag {
namespace ready_queue {

struct Task {
    std::size_t id;
    std::vector<std::size_t> dependencies;
    std::function<void()> operation;
};

struct RunStats {
    std::size_t completed_tasks = 0;
    double elapsed_ms = 0.0;
};

class Scheduler {
public:
    // A worker count of zero selects hardware_concurrency().
    // Invalid dependencies, duplicate IDs, cycles and task exceptions
    // are reported through standard C++ exceptions.
    RunStats run(
        const std::vector<Task>& tasks,
        std::size_t worker_count = 0
    ) const;
};

} // namespace ready_queue
} // namespace opdag
