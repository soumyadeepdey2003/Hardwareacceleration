#include "common/operation_dag.hpp"

#include <algorithm>
#include <condition_variable>
#include <exception>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <unordered_set>
#include <utility>

namespace kf::common {

OperationDAG::TaskId OperationDAG::add_operation(
    std::string name,
    Operation operation,
    const std::vector<TaskId>& dependencies
) {
    if (!operation) {
        throw std::invalid_argument("Operation callback is empty.");
    }

    std::unordered_set<TaskId> unique_dependencies;

    for (TaskId dependency : dependencies) {
        if (dependency >= nodes_.size()) {
            throw std::out_of_range(
                "A dependency must refer to an existing task."
            );
        }

        if (!unique_dependencies.insert(dependency).second) {
            throw std::invalid_argument(
                "Duplicate dependency detected."
            );
        }
    }

    const TaskId id = nodes_.size();

    Node node;
    node.name = std::move(name);
    node.operation = std::move(operation);
    node.dependency_count = dependencies.size();

    nodes_.push_back(std::move(node));

    for (TaskId dependency : dependencies) {
        nodes_[dependency].dependents.push_back(id);
    }

    return id;
}

std::size_t OperationDAG::size() const noexcept {
    return nodes_.size();
}

void OperationDAG::execute(std::size_t worker_count) const {
    const std::size_t task_count = nodes_.size();

    if (task_count == 0) {
        return;
    }

    if (worker_count == 0) {
        worker_count = std::thread::hardware_concurrency();
    }

    if (worker_count == 0) {
        worker_count = 1;
    }

    worker_count = std::min(worker_count, task_count);

    std::vector<std::size_t> remaining_dependencies;
    remaining_dependencies.reserve(task_count);

    std::queue<TaskId> ready_tasks;

    for (TaskId id = 0; id < task_count; ++id) {
        remaining_dependencies.push_back(
            nodes_[id].dependency_count
        );

        if (nodes_[id].dependency_count == 0) {
            ready_tasks.push(id);
        }
    }

    std::mutex mutex;
    std::condition_variable condition;

    std::size_t completed_tasks = 0;
    std::exception_ptr failure;

    auto worker = [&]() {
        while (true) {
            TaskId current_task = 0;

            {
                std::unique_lock<std::mutex> lock(mutex);

                condition.wait(lock, [&]() {
                    return failure ||
                           !ready_tasks.empty() ||
                           completed_tasks == task_count;
                });

                if (failure || completed_tasks == task_count) {
                    return;
                }

                current_task = ready_tasks.front();
                ready_tasks.pop();
            }

            try {
                nodes_[current_task].operation();
            } catch (...) {
                {
                    std::lock_guard<std::mutex> lock(mutex);

                    if (!failure) {
                        failure = std::current_exception();
                    }
                }

                condition.notify_all();
                return;
            }

            {
                std::lock_guard<std::mutex> lock(mutex);

                if (failure) {
                    condition.notify_all();
                    return;
                }

                ++completed_tasks;

                for (TaskId dependent :
                     nodes_[current_task].dependents) {

                    --remaining_dependencies[dependent];

                    if (remaining_dependencies[dependent] == 0) {
                        ready_tasks.push(dependent);
                    }
                }
            }

            condition.notify_all();
        }
    };

    std::vector<std::thread> workers;
    workers.reserve(worker_count);

    for (std::size_t i = 0; i < worker_count; ++i) {
        workers.emplace_back(worker);
    }

    for (std::thread& thread : workers) {
        thread.join();
    }

    if (failure) {
        std::rethrow_exception(failure);
    }

    if (completed_tasks != task_count) {
        throw std::runtime_error(
            "Operation DAG execution did not complete all tasks."
        );
    }
}

} // namespace kf::common
