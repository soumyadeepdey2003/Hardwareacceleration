#include "common/ready_queue_scheduler.hpp"

#include <atomic>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using opdag::ready_queue::Scheduler;
using opdag::ready_queue::Task;

static int failures = 0;

static void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "[PASS] " << name << "\n";
    } else {
        std::cout << "[FAIL] " << name << "\n";
        ++failures;
    }
}

static void test_empty_graph() {
    Scheduler scheduler;
    const auto stats = scheduler.run({}, 2);

    check(stats.completed_tasks == 0, "Empty graph");
}

static void test_dependency_chain() {
    constexpr std::size_t N = 1000;

    auto flags = std::make_unique<std::atomic<bool>[]>(N);

    for (std::size_t i = 0; i < N; ++i) {
        flags[i].store(false);
    }

    std::vector<Task> tasks;
    tasks.reserve(N);

    for (std::size_t i = 0; i < N; ++i) {
        Task task;
        task.id = i;

        if (i > 0) {
            task.dependencies.push_back(i - 1);
        }

        task.operation = [flags_ptr = flags.get(), i]() {
            if (i > 0 && !flags_ptr[i - 1].load()) {
                throw std::runtime_error("Dependency executed too early");
            }

            flags_ptr[i].store(true);
        };

        tasks.push_back(std::move(task));
    }

    Scheduler scheduler;
    const auto stats = scheduler.run(tasks, 4);

    bool all_completed = stats.completed_tasks == N;

    for (std::size_t i = 0; i < N; ++i) {
        all_completed = all_completed && flags[i].load();
    }

    check(all_completed, "1000-task dependency chain");
}

static void test_wide_graph() {
    constexpr std::size_t WIDTH = 256;

    std::atomic<std::size_t> executed{0};
    std::vector<Task> tasks;
    tasks.reserve(WIDTH);

    for (std::size_t i = 0; i < WIDTH; ++i) {
        Task task;
        task.id = i;
        task.operation = [&executed]() {
            executed.fetch_add(1);
        };
        tasks.push_back(std::move(task));
    }

    Scheduler scheduler;
    const auto stats = scheduler.run(tasks, 8);

    check(
        stats.completed_tasks == WIDTH &&
        executed.load() == WIDTH,
        "256 independent tasks"
    );
}

static void test_unknown_dependency() {
    std::vector<Task> tasks;

    Task task;
    task.id = 1;
    task.dependencies = {999};
    task.operation = []() {};
    tasks.push_back(std::move(task));

    bool rejected = false;

    try {
        Scheduler().run(tasks, 2);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, "Unknown dependency rejected");
}

static void test_duplicate_ids() {
    std::vector<Task> tasks;

    Task a;
    a.id = 7;
    a.operation = []() {};

    Task b;
    b.id = 7;
    b.operation = []() {};

    tasks.push_back(std::move(a));
    tasks.push_back(std::move(b));

    bool rejected = false;

    try {
        Scheduler().run(tasks, 2);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, "Duplicate task IDs rejected");
}

static void test_cycle() {
    std::vector<Task> tasks;

    Task a;
    a.id = 1;
    a.dependencies = {2};
    a.operation = []() {};

    Task b;
    b.id = 2;
    b.dependencies = {1};
    b.operation = []() {};

    tasks.push_back(std::move(a));
    tasks.push_back(std::move(b));

    bool rejected = false;

    try {
        Scheduler().run(tasks, 2);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, "Cyclic graph rejected");
}

static void test_task_exception() {
    std::vector<Task> tasks;

    Task task;
    task.id = 1;
    task.operation = []() {
        throw std::runtime_error("Intentional test exception");
    };

    tasks.push_back(std::move(task));

    bool propagated = false;

    try {
        Scheduler().run(tasks, 2);
    } catch (const std::runtime_error&) {
        propagated = true;
    }

    check(propagated, "Task exception propagated to caller");
}

int main() {
    std::cout << "\n===== READY-QUEUE SCHEDULER TESTS =====\n";

    test_empty_graph();
    test_dependency_chain();
    test_wide_graph();
    test_unknown_dependency();
    test_duplicate_ids();
    test_cycle();
    test_task_exception();

    std::cout << "\nFailures: " << failures << "\n";

    return failures == 0 ? 0 : 1;
}
