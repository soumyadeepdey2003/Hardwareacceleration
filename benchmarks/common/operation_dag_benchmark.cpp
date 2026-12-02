#include "common/operation_dag.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;

static double milliseconds(
    Clock::time_point start,
    Clock::time_point end
) {
    return std::chrono::duration<double, std::milli>(
        end - start
    ).count();
}

static double checksum(const std::vector<double>& values) {
    return std::accumulate(
        values.begin(), values.end(), 0.0
    );
}

int main(int argc, char** argv) {

    const std::string output_path =
        argc > 1
        ? argv[1]
        : "benchmarks/results/raw/operation_dag_benchmark.csv";

    const unsigned int detected_threads =
        std::thread::hardware_concurrency();

    const std::size_t workers =
        detected_threads == 0 ? 1 : detected_threads;

    const std::vector<std::size_t> workloads = {
        64, 256, 1024, 4096, 8192
    };

    constexpr int repetitions = 9;

    std::ofstream csv(output_path);

    if (!csv) {
        throw std::runtime_error(
            "Cannot create benchmark output file."
        );
    }

    csv << "workload,workers,repetitions,"
        << "sequential_median_ms,"
        << "dag_construction_ms,"
        << "dag_execution_median_ms,"
        << "dag_total_median_ms,"
        << "sequential_checksum,"
        << "dag_checksum\n";

    csv << std::setprecision(12);

    std::cout << "Atomic Operation DAG Benchmark\n";
    std::cout << "Detected CPU threads: " << workers << '\n';

    for (const std::size_t count : workloads) {

        std::vector<double> input(count);
        std::vector<double> sequential_output(count);
        std::vector<double> dag_output(count);

        for (std::size_t i = 0; i < count; ++i) {
            input[i] = static_cast<double>(i + 1) * 0.125;
        }

        // One independent multiplication per task.
        kf::common::OperationDAG dag;

        const auto construction_start = Clock::now();

        for (std::size_t i = 0; i < count; ++i) {
            dag.add_operation(
                "independent_multiplication",
                [&, i]() {
                    dag_output[i] = input[i] * 2.0;
                }
            );
        }

        const auto construction_end = Clock::now();

        const double construction_ms =
            milliseconds(construction_start, construction_end);

        std::vector<double> sequential_times;
        std::vector<double> dag_execution_times;
        std::vector<double> dag_total_times;

        // Warm-up.
        for (std::size_t i = 0; i < count; ++i) {
            sequential_output[i] = input[i] * 2.0;
        }

        dag.execute(workers);

        for (int repetition = 0;
             repetition < repetitions;
             ++repetition) {

            auto start = Clock::now();

            for (std::size_t i = 0; i < count; ++i) {
                sequential_output[i] = input[i] * 2.0;
            }

            auto end = Clock::now();

            sequential_times.push_back(
                milliseconds(start, end)
            );

            start = Clock::now();

            dag.execute(workers);

            end = Clock::now();

            const double execution_ms =
                milliseconds(start, end);

            dag_execution_times.push_back(execution_ms);

            dag_total_times.push_back(
                construction_ms + execution_ms
            );
        }

        const auto median = [](std::vector<double> values) {
            std::sort(values.begin(), values.end());
            return values[values.size() / 2];
        };

        const double sequential_median =
            median(sequential_times);

        const double dag_execution_median =
            median(dag_execution_times);

        const double dag_total_median =
            median(dag_total_times);

        const double sequential_sum =
            checksum(sequential_output);

        const double dag_sum =
            checksum(dag_output);

        if (sequential_sum != dag_sum) {
            throw std::runtime_error(
                "Numerical validation failed."
            );
        }

        csv << count << ','
            << workers << ','
            << repetitions << ','
            << sequential_median << ','
            << construction_ms << ','
            << dag_execution_median << ','
            << dag_total_median << ','
            << sequential_sum << ','
            << dag_sum << '\n';

        std::cout
            << "\nWorkload: " << count
            << "\nSequential median: "
            << sequential_median << " ms"
            << "\nDAG construction: "
            << construction_ms << " ms"
            << "\nDAG execution median: "
            << dag_execution_median << " ms"
            << "\nDAG total median: "
            << dag_total_median << " ms"
            << "\nValidation: PASSED\n";
    }

    csv.close();

    std::cout << "\nCSV saved: " << output_path << '\n';

    return 0;
}
