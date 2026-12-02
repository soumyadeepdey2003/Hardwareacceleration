#include "lkf/lkf_original.hpp"
#include "common/operation_dag.hpp"
#include "common/ready_queue_scheduler.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace kf::lkf;

namespace {

Track make_track(std::size_t index)
{
    Track track{};

    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        track.x[i] = 0.02 * static_cast<double>(index + i);
    }

    for (std::size_t r = 0; r < STATE_DIM; ++r) {
        for (std::size_t c = 0; c < STATE_DIM; ++c) {
            track.P[r * STATE_DIM + c] =
                (r == c) ? 1.5 + 0.1 * static_cast<double>(r) : 0.002;
        }
    }

    return track;
}

std::vector<Track> make_tracks(std::size_t count)
{
    std::vector<Track> result;
    result.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        result.push_back(make_track(i));
    }

    return result;
}

bool close_enough(double a, double b)
{
    return std::abs(a - b) <=
        1.0e-10 + 1.0e-9 * std::max(std::abs(a), std::abs(b));
}

bool compare(
    const std::vector<Track>& a,
    const std::vector<Track>& b)
{
    if (a.size() != b.size()) {
        return false;
    }

    for (std::size_t i = 0; i < a.size(); ++i) {
        for (std::size_t j = 0; j < STATE_DIM; ++j) {
            if (!close_enough(a[i].x[j], b[i].x[j])) {
                return false;
            }
        }

        for (std::size_t j = 0; j < STATE_DIM * STATE_DIM; ++j) {
            if (!close_enough(a[i].P[j], b[i].P[j])) {
                return false;
            }
        }
    }

    return true;
}

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void run_case(std::size_t count, std::size_t workers)
{
    Parameters parameters;
    parameters.dt = 0.05;
    parameters.acceleration_variance = 0.2;

    Measurement measurement;
    measurement.valid = true;
    measurement.z = {1.0, 2.0, 3.0};

    const auto initial = make_tracks(count);

    auto sequential = initial;

    for (Track& track : sequential) {
        require(
            original_sequential_step(track, measurement, parameters),
            "Sequential update failed."
        );
    }

    auto dag_result = initial;
    kf::common::OperationDAG graph;
    std::vector<unsigned char> dag_success(count, 1);

    for (std::size_t i = 0; i < count; ++i) {
        graph.add_operation(
            "test_track_" + std::to_string(i),
            [&dag_result, &measurement, &parameters, &dag_success, i]() {
                dag_success[i] = original_sequential_step(
                    dag_result[i], measurement, parameters
                ) ? 1 : 0;
            }
        );
    }

    graph.execute(workers);

    require(
        std::all_of(dag_success.begin(), dag_success.end(),
                    [](unsigned char x) { return x != 0; }),
        "OperationDAG track update failed."
    );

    require(
        compare(sequential, dag_result),
        "OperationDAG result differs from sequential reference."
    );

    auto ready_result = initial;
    opdag::ready_queue::Scheduler scheduler;
    std::vector<opdag::ready_queue::Task> tasks;
    std::vector<unsigned char> ready_success(count, 1);

    tasks.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        tasks.push_back(opdag::ready_queue::Task{
            i,
            {},
            [&ready_result, &measurement, &parameters, &ready_success, i]() {
                ready_success[i] = original_sequential_step(
                    ready_result[i], measurement, parameters
                ) ? 1 : 0;
            }
        });
    }

    const auto stats = scheduler.run(tasks, workers);

    require(
        stats.completed_tasks == count,
        "ReadyQueue did not complete every track."
    );

    require(
        std::all_of(ready_success.begin(), ready_success.end(),
                    [](unsigned char x) { return x != 0; }),
        "ReadyQueue track update failed."
    );

    require(
        compare(sequential, ready_result),
        "ReadyQueue result differs from sequential reference."
    );
}

} // namespace

int main()
{
    try {
        std::cout << "===== THREE-WAY ORIGINAL LKF VALIDATION =====\n";

        const std::vector<std::size_t> sizes{1, 2, 4, 8, 16, 32, 64};
        const std::vector<std::size_t> workers{1, 2, 4, 8, 0};

        for (std::size_t count : sizes) {
            for (std::size_t worker_count : workers) {
                run_case(count, worker_count);

                std::cout
                    << "[PASS] tracks=" << count
                    << ", workers=" << worker_count << '\n';
            }
        }

        std::cout << "\nALL THREE-WAY LKF TESTS PASSED\n";
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}