#include "common/ready_queue_scheduler.hpp"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace opdag {
namespace ready_queue {

RunStats Scheduler::run(
    const std::vector<Task>& tasks,
    std::size_t worker_count
) const {
    using Clock = std::chrono::steady_clock;

    RunStats result;

    if (tasks.empty()) {
        return result;
    }

    const std::size_t count = tasks.size();

    std::unordered_map<std::size_t, std::size_t> index_of;
    index_of.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        if (!tasks[i].operation) {
            throw std::invalid_argument("Task has an empty operation");
        }

        const auto inserted = index_of.emplace(tasks[i].id, i);

        if (!inserted.second) {
            throw std::invalid_argument("Duplicate task ID");
        }
    }

    std::vector<std::vector<std::size_t>> successors(count);
    std::vector<std::size_t> indegree(count, 0);

    for (std::size_t i = 0; i < count; ++i) {
        for (const std::size_t dependency_id : tasks[i].dependencies) {
            const auto found = index_of.find(dependency_id);

            if (found == index_of.end()) {
                throw std::invalid_argument("Unknown dependency ID");
            }

            const std::size_t dependency_index = found->second;

            if (dependency_index == i) {
                throw std::invalid_argument("A task cannot depend on itself");
            }

            successors[dependency_index].push_back(i);
            ++indegree[i];
        }
    }

    // Detect cycles before starting worker threads.
    {
        std::vector<std::size_t> degree_copy = indegree;
        std::queue<std::size_t> validation_queue;

        for (std::size_t i = 0; i < count; ++i) {
            if (degree_copy[i] == 0) {
                validation_queue.push(i);
            }
        }

        std::size_t visited = 0;

        while (!validation_queue.empty()) {
            const std::size_t current = validation_queue.front();
            validation_queue.pop();
            ++visited;

            for (const std::size_t next : successors[current]) {
                if (--degree_copy[next] == 0) {
                    validation_queue.push(next);
                }
            }
        }

        if (visited != count) {
            throw std::invalid_argument("Dependency graph contains a cycle");
        }
    }

    if (worker_count == 0) {
        worker_count = std::thread::hardware_concurrency();
    }

    if (worker_count == 0) {
        worker_count = 1;
    }

    worker_count = std::min(worker_count, count);

    std::queue<std::size_t> ready;

    for (std::size_t i = 0; i < count; ++i) {
        if (indegree[i] == 0) {
            ready.push(i);
        }
    }

    std::mutex mutex;
    std::condition_variable condition;
    std::size_t remaining = count;
    std::exception_ptr failure;

    const auto start = Clock::now();

    auto worker = [&]() {
        while (true) {
            std::size_t current = 0;

            {
                std::unique_lock<std::mutex> lock(mutex);

                condition.wait(lock, [&]() {
                    return failure || remaining == 0 || !ready.empty();
                });

                if (failure || remaining == 0) {
                    return;
                }

                current = ready.front();
                ready.pop();
            }

            try {
                tasks[current].operation();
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

                --remaining;

                if (!failure) {
                    for (const std::size_t next : successors[current]) {
                        if (--indegree[next] == 0) {
                            ready.push(next);
                        }
                    }
                }
            }

            condition.notify_all();
        }
    };

    std::vector<std::thread> workers;
    workers.reserve(worker_count);

    try {
        for (std::size_t i = 0; i < worker_count; ++i) {
            workers.emplace_back(worker);
        }
    } catch (...) {
        {
            std::lock_guard<std::mutex> lock(mutex);
            failure = std::current_exception();
        }

        condition.notify_all();

        for (auto& thread : workers) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        std::rethrow_exception(failure);
    }

    for (auto& thread : workers) {
        thread.join();
    }

    if (failure) {
        std::rethrow_exception(failure);
    }

    result.completed_tasks = count;

    const auto finish = Clock::now();

    result.elapsed_ms =
        std::chrono::duration<double, std::milli>(finish - start).count();

    return result;
}

} // namespace ready_queue
} // namespace opdag
