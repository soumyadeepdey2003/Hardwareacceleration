#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace kf::common {

class OperationDAG {
public:
    using TaskId = std::size_t;
    using Operation = std::function<void()>;

    OperationDAG() = default;

    // Every task should represent one atomic operation.
    // Dependencies must refer to tasks already added.
    TaskId add_operation(
        std::string name,
        Operation operation,
        const std::vector<TaskId>& dependencies = {}
    );

    // Executes independent ready tasks concurrently.
    // A task starts only after all its dependencies finish.
    void execute(std::size_t worker_count = 0) const;

    std::size_t size() const noexcept;

private:
    struct Node {
        std::string name;
        Operation operation;
        std::vector<TaskId> dependents;
        std::size_t dependency_count = 0;
    };

    std::vector<Node> nodes_;
};

} // namespace kf::common
