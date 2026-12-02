#include "common/ready_queue_scheduler.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using opdag::ready_queue::Scheduler;
using opdag::ready_queue::Task;

using Clock = std::chrono::steady_clock;

static double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

static std::vector<Task> make_graph(
    std::size_t width,
    std::size_t depth,
    std::size_t work,
    std::atomic<std::uint64_t>& checksum
) {
    std::vector<Task> tasks;
    tasks.reserve(width * depth);

    for (std::size_t layer = 0; layer < depth; ++layer) {
        for (std::size_t column = 0; column < width; ++column) {
            const std::size_t id = layer * width + column;

            Task task;
            task.id = id;

            if (layer > 0) {
                const std::size_t previous_start = (layer - 1) * width;

                for (std::size_t p = 0; p < width; ++p) {
                    task.dependencies.push_back(previous_start + p);
                }
            }

            task.operation = [&checksum, work, id]() {
                std::uint64_t value =
                    (static_cast<std::uint64_t>(id) + 1ULL) | 1ULL;

                for (std::size_t k = 0; k < work; ++k) {
                    value = value * 1664525ULL + 1013904223ULL;
                }

                checksum.fetch_add(value, std::memory_order_relaxed);
            };

            tasks.push_back(std::move(task));
        }
    }

    return tasks;
}

static double run_sequential(const std::vector<Task>& tasks) {
    const auto start = Clock::now();

    for (const auto& task : tasks) {
        task.operation();
    }

    const auto finish = Clock::now();

    return std::chrono::duration<double, std::milli>(
        finish - start
    ).count();
}

int main(int argc, char** argv) {
    const std::string output_path =
        argc > 1
        ? argv[1]
        : "benchmarks/results/raw/ready_queue_scheduler.csv";

    std::filesystem::create_directories(
        std::filesystem::path(output_path).parent_path()
    );

    std::ofstream output(output_path);

    if (!output) {
        std::cerr << "Cannot open CSV output: " << output_path << "\n";
        return 1;
    }

    output
        << "tasks,width,depth,work_per_task,threads,"
        << "sequential_median_ms,ready_queue_median_ms,"
        << "speedup,completed_tasks,checksum\n";

    const std::vector<std::size_t> widths = {8, 32};
    const std::vector<std::size_t> depths = {8, 16};
    const std::vector<std::size_t> work_values = {1000, 10000};
    const std::vector<std::size_t> thread_values = {1, 2, 4, 8};

    constexpr int repetitions = 3;

    Scheduler scheduler;

    for (const auto width : widths) {
        for (const auto depth : depths) {
            for (const auto work : work_values) {
                std::atomic<std::uint64_t> checksum{0};

                auto tasks = make_graph(
                    width,
                    depth,
                    work,
                    checksum
                );

                std::vector<double> sequential_samples;

                for (int r = 0; r < repetitions; ++r) {
                    checksum.store(0);
                    sequential_samples.push_back(
                        run_sequential(tasks)
                    );
                }

                const double sequential_ms =
                    median(sequential_samples);

                for (const auto threads : thread_values) {
                    std::vector<double> parallel_samples;
                    std::size_t completed = 0;
                    std::uint64_t final_checksum = 0;

                    for (int r = 0; r < repetitions; ++r) {
                        checksum.store(0);

                        const auto stats =
                            scheduler.run(tasks, threads);

                        parallel_samples.push_back(stats.elapsed_ms);
                        completed = stats.completed_tasks;
                        final_checksum = checksum.load();
                    }

                    const double parallel_ms =
                        median(parallel_samples);

                    const double speedup =
                        parallel_ms > 0.0
                        ? sequential_ms / parallel_ms
                        : 0.0;

                    output
                        << tasks.size() << ","
                        << width << ","
                        << depth << ","
                        << work << ","
                        << threads << ","
                        << std::setprecision(10)
                        << sequential_ms << ","
                        << parallel_ms << ","
                        << speedup << ","
                        << completed << ","
                        << final_checksum << "\n";

                    std::cout
                        << "Tasks=" << tasks.size()
                        << " Work=" << work
                        << " Threads=" << threads
                        << " Sequential=" << sequential_ms << " ms"
                        << " ReadyQueue=" << parallel_ms << " ms"
                        << " Speedup=" << speedup
                        << "x\n";
                }
            }
        }
    }

    output.close();

    std::cout << "\nCSV written to: " << output_path << "\n";
    return 0;
}
