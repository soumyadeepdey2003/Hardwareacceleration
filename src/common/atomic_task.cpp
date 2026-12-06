#include <vector>
#include <cstddef>
#include <cstdint>

namespace lkf_ekf::common {

enum class Operation {
    Add,
    Subtract,
    Multiply,
    Divide,
    Other
};

struct AtomicTask {
    std::uint64_t id = 0;
    Operation operation = Operation::Other;
    std::vector<std::uint64_t> dependencies;
};

// Exactly one arithmetic or other primitive operation per task.
// Dependencies identify tasks that must finish first.
// Independent ready tasks may be scheduled concurrently.

bool dependencies_satisfied(
    const AtomicTask& task,
    const std::vector<std::uint64_t>& completed)
{
    for (const auto dependency : task.dependencies) {
        bool found = false;

        for (const auto done : completed)
            if (done == dependency) {
                found = true;
                break;
            }

        if (!found)
            return false;
    }

    return true;
}

} // namespace lkf_ekf::common
