#include "common/ready_queue_scheduler.hpp"

#include <atomic>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using opdag::ready_queue::Scheduler;
using opdag::ready_queue::Task;

static bool run_stress(std::size_t worker_count) {
    constexpr std::size_t WIDTH = 24;
    constexpr std::size_t DEPTH = 12;
    constexpr std::size_t TOTAL = WIDTH * DEPTH;

    auto completed = std::make_unique<std::atomic<std::size_t>[]>(DEPTH);
    auto executions = std::make_unique<std::atomic<std::size_t>[]>(TOTAL);

    std::atomic<std::size_t> violations{0};

    for (std::size_t i = 0; i < DEPTH; ++i)
        completed[i].store(0);

    for (std::size_t i = 0; i < TOTAL; ++i)
        executions[i].store(0);

    std::vector<Task> tasks;
    tasks.reserve(TOTAL);

    for (std::size_t layer = 0; layer < DEPTH; ++layer) {
        for (std::size_t column = 0; column < WIDTH; ++column) {
            const std::size_t id = layer * WIDTH + column;

            Task task;
            task.id = id;

            if (layer > 0) {
                const std::size_t previous_start = (layer - 1) * WIDTH;

                for (std::size_t p = 0; p < WIDTH; ++p)
                    task.dependencies.push_back(previous_start + p);
            }

            task.operation =
                [layer, id,
                 completed_ptr = completed.get(),
                 execution_ptr = executions.get(),
                 violation_ptr = &violations]() {

                    if (layer > 0 &&
                        completed_ptr[layer - 1].load() != WIDTH) {
                        violation_ptr->fetch_add(1);
                    }

                    execution_ptr[id].fetch_add(1);
                    completed_ptr[layer].fetch_add(1);
                };

            tasks.push_back(std::move(task));
        }
    }

    Scheduler scheduler;
    const auto stats = scheduler.run(tasks, worker_count);

    if (stats.completed_tasks != TOTAL)
        return false;

    if (violations.load() != 0)
        return false;

    for (std::size_t i = 0; i < DEPTH; ++i) {
        if (completed[i].load() != WIDTH)
            return false;
    }

    for (std::size_t i = 0; i < TOTAL; ++i) {
        if (executions[i].load() != 1)
            return false;
    }

    return true;
}

int main() {
    std::cout << "\n===== READY QUEUE STRESS VALIDATION =====\n";

    const std::vector<std::size_t> workers = {1, 2, 4, 8, 0};

    int failures = 0;

    for (const auto worker_count : workers) {
        bool passed = true;

        for (int repetition = 0; repetition < 10; ++repetition) {
            if (!run_stress(worker_count)) {
                passed = false;
                break;
            }
        }

        std::cout
            << (passed ? "[PASS] " : "[FAIL] ")
            << "Workers=" << worker_count
            << ", 10 repetitions, 288 tasks per repetition\n";

        if (!passed)
            ++failures;
    }

    std::cout << "\nFailures: " << failures << "\n";

    return failures == 0 ? 0 : 1;
}
