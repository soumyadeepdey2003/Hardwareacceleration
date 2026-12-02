#include "lkf/lkf_original.hpp"

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

using namespace kf::lkf;

static Track make_track(std::size_t index)
{
    Track track{};

    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        track.x[i] = 0.01 * static_cast<double>(index + i);
    }

    for (std::size_t r = 0; r < STATE_DIM; ++r) {
        for (std::size_t c = 0; c < STATE_DIM; ++c) {
            track.P[r * STATE_DIM + c] =
                (r == c) ? 2.0 + 0.1 * r : 0.001;
        }
    }

    return track;
}

template <typename Function>
double measure_ms(Function function)
{
    const auto start = std::chrono::steady_clock::now();
    function();
    const auto stop = std::chrono::steady_clock::now();

    return std::chrono::duration<double, std::milli>(
        stop - start).count();
}

int main()
{
    Parameters parameters;
    parameters.dt = 0.05;
    parameters.acceleration_variance = 0.2;

    Measurement measurement;
    measurement.valid = true;
    measurement.z = {1.0, 2.0, 3.0};

    const std::vector<std::size_t> workload_sizes{
        1, 2, 4, 8
    };

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "tracks,sequential_ms,dag_parallel_ms,"
                 "sequential_checksum,parallel_checksum\n";

    for (const std::size_t count : workload_sizes) {
        std::vector<Track> sequential(count);
        std::vector<Track> parallel(count);

        for (std::size_t i = 0; i < count; ++i) {
            sequential[i] = make_track(i);
            parallel[i] = sequential[i];
        }

        double sequential_checksum = 0.0;
        double parallel_checksum = 0.0;

        const double sequential_ms = measure_ms([&]() {
            for (Track& track : sequential) {
                if (!original_sequential_step(
                        track, measurement, parameters)) {
                    std::cerr << "Sequential benchmark update failed.\n";
                    std::exit(EXIT_FAILURE);
                }
            }
        });

        const double parallel_ms = measure_ms([&]() {
            for (Track& track : parallel) {
                if (!original_parallel_step(
                        track, measurement, parameters, 4)) {
                    std::cerr << "DAG benchmark update failed.\n";
                    std::exit(EXIT_FAILURE);
                }
            }
        });

        for (const Track& track : sequential) {
            for (double value : track.x) {
                sequential_checksum += value;
            }
        }

        for (const Track& track : parallel) {
            for (double value : track.x) {
                parallel_checksum += value;
            }
        }

        std::cout
            << count << ','
            << sequential_ms << ','
            << parallel_ms << ','
            << sequential_checksum << ','
            << parallel_checksum << '\n';
    }

    return EXIT_SUCCESS;
}