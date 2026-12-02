#include "lkf/lkf_original.hpp"
#include "common/operation_dag.hpp"
#include "common/ready_queue_scheduler.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace kf::lkf;

namespace {

using Clock = std::chrono::steady_clock;

Track make_track(std::size_t index)
{
    Track track{};

    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        track.x[i] = 0.01 * static_cast<double>(index + i);
    }

    for (std::size_t r = 0; r < STATE_DIM; ++r) {
        for (std::size_t c = 0; c < STATE_DIM; ++c) {
            track.P[r * STATE_DIM + c] =
                (r == c) ? 2.0 + 0.1 * static_cast<double>(r) : 0.001;
        }
    }

    return track;
}

std::vector<Track> make_tracks(std::size_t count)
{
    std::vector<Track> tracks;
    tracks.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        tracks.push_back(make_track(i));
    }

    return tracks;
}

bool update_sequential(
    std::vector<Track>& tracks,
    const Measurement& measurement,
    const Parameters& parameters)
{
    for (Track& track : tracks) {
        if (!original_sequential_step(track, measurement, parameters)) {
            return false;
        }
    }

    return true;
}

// One independent DAG task per track.
// Each task executes the exact same sequential LKF update.
bool update_operation_dag(
    std::vector<Track>& tracks,
    const Measurement& measurement,
    const Parameters& parameters,
    std::size_t workers)
{
    kf::common::OperationDAG graph;
    std::vector<unsigned char> succeeded(tracks.size(), 1);

    for (std::size_t i = 0; i < tracks.size(); ++i) {
        graph.add_operation(
            "original_lkf_track_" + std::to_string(i),
            [&tracks, &measurement, &parameters, &succeeded, i]() {
                succeeded[i] = original_sequential_step(
                    tracks[i], measurement, parameters
                ) ? 1 : 0;
            }
        );
    }

    graph.execute(workers);

    return std::all_of(
        succeeded.begin(),
        succeeded.end(),
        [](unsigned char value) { return value != 0; }
    );
}

// One independent ReadyQueue task per track.
// The task executes the same sequential LKF update.
bool update_ready_queue(
    std::vector<Track>& tracks,
    const Measurement& measurement,
    const Parameters& parameters,
    std::size_t workers)
{
    opdag::ready_queue::Scheduler scheduler;
    std::vector<opdag::ready_queue::Task> tasks;
    std::vector<unsigned char> succeeded(tracks.size(), 1);

    tasks.reserve(tracks.size());

    for (std::size_t i = 0; i < tracks.size(); ++i) {
        tasks.push_back(opdag::ready_queue::Task{
            i,
            {},
            [&tracks, &measurement, &parameters, &succeeded, i]() {
                succeeded[i] = original_sequential_step(
                    tracks[i], measurement, parameters
                ) ? 1 : 0;
            }
        });
    }

    const auto stats = scheduler.run(tasks, workers);

    if (stats.completed_tasks != tracks.size()) {
        return false;
    }

    return std::all_of(
        succeeded.begin(),
        succeeded.end(),
        [](unsigned char value) { return value != 0; }
    );
}

bool close_enough(double a, double b)
{
    constexpr double absolute_tolerance = 1.0e-10;
    constexpr double relative_tolerance = 1.0e-9;

    const double difference = std::abs(a - b);
    const double scale = std::max(std::abs(a), std::abs(b));

    return difference <= absolute_tolerance + relative_tolerance * scale;
}

bool equivalent(
    const std::vector<Track>& reference,
    const std::vector<Track>& candidate)
{
    if (reference.size() != candidate.size()) {
        return false;
    }

    for (std::size_t i = 0; i < reference.size(); ++i) {
        for (std::size_t j = 0; j < STATE_DIM; ++j) {
            if (!close_enough(reference[i].x[j], candidate[i].x[j])) {
                return false;
            }
        }

        for (std::size_t j = 0; j < STATE_DIM * STATE_DIM; ++j) {
            if (!close_enough(reference[i].P[j], candidate[i].P[j])) {
                return false;
            }
        }
    }

    return true;
}

bool finite_and_symmetric(const std::vector<Track>& tracks)
{
    for (const Track& track : tracks) {
        for (double value : track.x) {
            if (!std::isfinite(value)) {
                return false;
            }
        }

        for (double value : track.P) {
            if (!std::isfinite(value)) {
                return false;
            }
        }

        for (std::size_t r = 0; r < STATE_DIM; ++r) {
            for (std::size_t c = 0; c < STATE_DIM; ++c) {
                if (!close_enough(
                    track.P[r * STATE_DIM + c],
                    track.P[c * STATE_DIM + r])) {
                    return false;
                }
            }
        }
    }

    return true;
}

double checksum(const std::vector<Track>& tracks)
{
    double value = 0.0;

    for (const Track& track : tracks) {
        for (double x : track.x) {
            value += x;
        }

        for (double p : track.P) {
            value += p;
        }
    }

    return value;
}

struct Timing {
    double median_ms = 0.0;
    double minimum_ms = 0.0;
    double maximum_ms = 0.0;
    double updates_per_second = 0.0;
    double checksum_value = 0.0;
};

template <typename Update>
Timing measure(
    const std::vector<Track>& initial,
    const std::vector<Track>& reference,
    const Measurement& measurement,
    const Parameters& parameters,
    std::size_t workers,
    std::size_t warmups,
    std::size_t repetitions,
    Update update)
{
    for (std::size_t i = 0; i < warmups; ++i) {
        auto working = initial;

        if (!update(working, measurement, parameters, workers)) {
            throw std::runtime_error("Warm-up update failed.");
        }

        if (!equivalent(reference, working)) {
            throw std::runtime_error("Warm-up numerical mismatch.");
        }
    }

    std::vector<double> samples;
    samples.reserve(repetitions);

    std::vector<Track> last_result;

    for (std::size_t repetition = 0; repetition < repetitions; ++repetition) {
        // Input copying is outside the timed region for every implementation.
        auto working = initial;

        const auto start = Clock::now();
        const bool success = update(
            working, measurement, parameters, workers
        );
        const auto stop = Clock::now();

        if (!success) {
            throw std::runtime_error("Timed update failed.");
        }

        if (!equivalent(reference, working)) {
            throw std::runtime_error("Numerical mismatch during benchmark.");
        }

        if (!finite_and_symmetric(working)) {
            throw std::runtime_error("Finite-value or covariance symmetry check failed.");
        }

        samples.push_back(
            std::chrono::duration<double, std::milli>(stop - start).count()
        );

        last_result = std::move(working);
    }

    std::sort(samples.begin(), samples.end());

    Timing result;
    result.minimum_ms = samples.front();
    result.maximum_ms = samples.back();

    if (samples.size() % 2 == 0) {
        const std::size_t middle = samples.size() / 2;
        result.median_ms = (samples[middle - 1] + samples[middle]) / 2.0;
    } else {
        result.median_ms = samples[samples.size() / 2];
    }

    if (result.median_ms > 0.0) {
        result.updates_per_second =
            static_cast<double>(initial.size()) * 1000.0 / result.median_ms;
    }

    result.checksum_value = checksum(last_result);
    return result;
}

struct Options {
    std::size_t workers = 4;
    std::size_t warmups = 2;
    std::size_t repetitions = 9;
    std::size_t max_tracks = 128;
    std::string output =
        "benchmarks/results/original_lkf_three_way_scheduler.csv";
};

Options parse_options(int argc, char** argv)
{
    Options options;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];

        auto read_value = [&](const char* name) -> std::size_t {
            if (i + 1 >= argc) {
                throw std::invalid_argument(
                    std::string("Missing value for ") + name
                );
            }

            return static_cast<std::size_t>(std::stoull(argv[++i]));
        };

        if (argument == "--workers") {
            options.workers = read_value("--workers");
        } else if (argument == "--warmups") {
            options.warmups = read_value("--warmups");
        } else if (argument == "--repetitions") {
            options.repetitions = read_value("--repetitions");
        } else if (argument == "--max-tracks") {
            options.max_tracks = read_value("--max-tracks");
        } else if (argument == "--output") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for --output");
            }
            options.output = argv[++i];
        } else {
            throw std::invalid_argument("Unknown argument: " + argument);
        }
    }

    if (options.repetitions == 0) {
        throw std::invalid_argument("Repetitions must be greater than zero.");
    }

    if (options.max_tracks == 0) {
        throw std::invalid_argument("Maximum tracks must be greater than zero.");
    }

    return options;
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const Options options = parse_options(argc, argv);

        Parameters parameters;
        parameters.dt = 0.05;
        parameters.acceleration_variance = 0.2;

        Measurement measurement;
        measurement.valid = true;
        measurement.z = {1.0, 2.0, 3.0};

        std::ofstream output(options.output);

        if (!output) {
            throw std::runtime_error("Cannot open benchmark CSV output.");
        }

        output << "tracks,workers,path,median_ms,min_ms,max_ms,"
                  "updates_per_second,checksum\n";

        std::cout << std::fixed << std::setprecision(8);

        const std::vector<std::size_t> candidate_sizes{
            1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024
        };

        std::vector<std::size_t> workload_sizes;

        for (std::size_t count : candidate_sizes) {
            if (count <= options.max_tracks) {
                workload_sizes.push_back(count);
            }
        }

        if (workload_sizes.empty() ||
            workload_sizes.back() != options.max_tracks) {
            workload_sizes.push_back(options.max_tracks);
        }

        std::cout << "===== ORIGINAL LKF THREE-WAY SCHEDULER BENCHMARK =====\n";
        std::cout << "Workers: " << options.workers << "\n";
        std::cout << "Warm-ups: " << options.warmups << "\n";
        std::cout << "Repetitions: " << options.repetitions << "\n";

        for (const std::size_t count : workload_sizes) {
            const auto initial = make_tracks(count);

            auto reference = initial;

            if (!update_sequential(reference, measurement, parameters)) {
                throw std::runtime_error("Sequential reference update failed.");
            }

            if (!finite_and_symmetric(reference)) {
                throw std::runtime_error("Sequential reference failed numerical checks.");
            }

            const auto sequential = measure(
                initial, reference, measurement, parameters,
                options.workers, options.warmups, options.repetitions,
                [](auto& tracks, const auto& m, const auto& p, std::size_t) {
                    return update_sequential(tracks, m, p);
                }
            );

            const auto operation_dag = measure(
                initial, reference, measurement, parameters,
                options.workers, options.warmups, options.repetitions,
                update_operation_dag
            );

            const auto ready_queue = measure(
                initial, reference, measurement, parameters,
                options.workers, options.warmups, options.repetitions,
                update_ready_queue
            );

            const auto write_row = [&](const char* name, const Timing& timing) {
                output << count << ','
                       << options.workers << ','
                       << name << ','
                       << timing.median_ms << ','
                       << timing.minimum_ms << ','
                       << timing.maximum_ms << ','
                       << timing.updates_per_second << ','
                       << timing.checksum_value << '\n';
            };

            write_row("sequential", sequential);
            write_row("operation_dag_track_tasks", operation_dag);
            write_row("ready_queue_track_tasks", ready_queue);

            std::cout
                << "Tracks=" << count
                << " | Sequential=" << sequential.median_ms
                << " ms | OperationDAG=" << operation_dag.median_ms
                << " ms | ReadyQueue=" << ready_queue.median_ms
                << " ms\n";

            if (!close_enough(
                sequential.checksum_value,
                operation_dag.checksum_value) ||
                !close_enough(
                sequential.checksum_value,
                ready_queue.checksum_value)) {
                throw std::runtime_error("Checksum disagreement.");
            }
        }

        output.close();

        if (!output) {
            throw std::runtime_error("CSV output finalization failed.");
        }

        std::cout << "\n[PASS] Numerical equivalence checked for every workload.\n";
        std::cout << "[PASS] Covariance symmetry and finite values checked.\n";
        std::cout << "[PASS] CSV written to: " << options.output << "\n";
        std::cout << "\nBenchmark completed.\n";

        return EXIT_SUCCESS;
    }
    catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}