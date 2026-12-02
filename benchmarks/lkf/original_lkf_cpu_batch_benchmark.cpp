#include "lkf/lkf_batch_cpu.hpp"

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

namespace {

using namespace kf::lkf;
using Clock = std::chrono::steady_clock;

struct Options {
    std::size_t workers = 4;
    std::size_t warmups = 3;
    std::size_t repetitions = 11;
    std::size_t max_tracks = 10000;
    std::string csv =
        "benchmarks/results/original_lkf_cpu_batch.csv";
};

std::size_t read_size(
    int& index,
    int argc,
    char** argv,
    const char* option)
{
    if (index + 1 >= argc) {
        throw std::invalid_argument(
            std::string("Missing value for ") + option
        );
    }

    return static_cast<std::size_t>(
        std::stoull(argv[++index])
    );
}

Options parse_options(int argc, char** argv)
{
    Options options;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];

        if (argument == "--workers") {
            options.workers = read_size(i, argc, argv, "--workers");
        }
        else if (argument == "--warmups") {
            options.warmups = read_size(i, argc, argv, "--warmups");
        }
        else if (argument == "--repetitions") {
            options.repetitions = read_size(i, argc, argv, "--repetitions");
        }
        else if (argument == "--max-tracks") {
            options.max_tracks = read_size(i, argc, argv, "--max-tracks");
        }
        else if (argument == "--csv") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for --csv");
            }
            options.csv = argv[++i];
        }
        else {
            throw std::invalid_argument("Unknown option: " + argument);
        }
    }

    if (options.repetitions == 0 || options.max_tracks == 0) {
        throw std::invalid_argument(
            "Repetitions and maximum tracks must be positive."
        );
    }

    return options;
}

Track make_track(std::size_t index)
{
    Track track{};

    for (std::size_t i = 0; i < STATE_DIM; ++i) {
        track.x[i] =
            0.01 * static_cast<double>(index + 1) +
            0.05 * static_cast<double>(i);
    }

    for (std::size_t r = 0; r < STATE_DIM; ++r) {
        for (std::size_t c = 0; c < STATE_DIM; ++c) {
            track.P[r * STATE_DIM + c] =
                (r == c)
                ? 1.5 + 0.1 * static_cast<double>(r)
                : 0.0005 * static_cast<double>(1 + r + c);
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

std::vector<Measurement> make_measurements(std::size_t count)
{
    std::vector<Measurement> measurements(count);

    for (std::size_t i = 0; i < count; ++i) {
        const double k = static_cast<double>(i);

        measurements[i].z = {
            0.2 + 0.001 * k,
            0.4 + 0.002 * k,
            0.6 + 0.003 * k
        };
    }

    return measurements;
}

Parameters make_parameters()
{
    Parameters p;
    p.dt = 0.02;
    p.acceleration_variance = 0.15;
    p.R = {
        0.5,   0.01,  0.005,
        0.01,  0.6,   0.008,
        0.005, 0.008, 0.7
    };
    return p;
}

bool close_enough(double a, double b)
{
    return std::abs(a - b) <=
        1.0e-10 + 1.0e-9 * std::max(std::abs(a), std::abs(b));
}

bool equivalent(
    const std::vector<Track>& a,
    const std::vector<Track>& b)
{
    if (a.size() != b.size()) {
        return false;
    }

    for (std::size_t n = 0; n < a.size(); ++n) {
        for (std::size_t i = 0; i < STATE_DIM; ++i) {
            if (!close_enough(a[n].x[i], b[n].x[i])) {
                return false;
            }
        }

        for (std::size_t i = 0; i < STATE_DIM * STATE_DIM; ++i) {
            if (!close_enough(a[n].P[i], b[n].P[i])) {
                return false;
            }
        }
    }

    return true;
}

double checksum(const std::vector<Track>& tracks)
{
    double sum = 0.0;

    for (const Track& track : tracks) {
        for (double value : track.x) {
            sum += value;
        }

        for (double value : track.P) {
            sum += value;
        }
    }

    return sum;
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
    const std::vector<Measurement>& measurements,
    const Parameters& parameters,
    std::size_t workers,
    std::size_t warmups,
    std::size_t repetitions,
    Update update)
{
    for (std::size_t i = 0; i < warmups; ++i) {
        auto working = initial;

        if (!update(working, measurements, parameters, workers)) {
            throw std::runtime_error("Warm-up update failed.");
        }

        if (!equivalent(reference, working)) {
            throw std::runtime_error("Warm-up numerical mismatch.");
        }
    }

    std::vector<double> samples;
    samples.reserve(repetitions);

    std::vector<Track> last_result;

    for (std::size_t i = 0; i < repetitions; ++i) {
        // The common input copy is outside the measured region.
        auto working = initial;

        const auto start = Clock::now();

        const bool success =
            update(working, measurements, parameters, workers);

        const auto stop = Clock::now();

        if (!success) {
            throw std::runtime_error("Timed update failed.");
        }

        if (!equivalent(reference, working)) {
            throw std::runtime_error("Numerical mismatch during timing.");
        }

        samples.push_back(
            std::chrono::duration<double, std::milli>(
                stop - start
            ).count()
        );

        last_result = std::move(working);
    }

    std::sort(samples.begin(), samples.end());

    Timing timing;
    timing.minimum_ms = samples.front();
    timing.maximum_ms = samples.back();

    if (samples.size() % 2 == 0) {
        const std::size_t middle = samples.size() / 2;
        timing.median_ms =
            0.5 * (samples[middle - 1] + samples[middle]);
    }
    else {
        timing.median_ms = samples[samples.size() / 2];
    }

    if (timing.median_ms > 0.0) {
        timing.updates_per_second =
            static_cast<double>(initial.size()) * 1000.0 /
            timing.median_ms;
    }

    timing.checksum_value = checksum(last_result);
    return timing;
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const Options options = parse_options(argc, argv);
        const Parameters parameters = make_parameters();

        std::ofstream output(options.csv);

        if (!output) {
            throw std::runtime_error("Cannot open CSV output.");
        }

        output
            << "tracks,workers,path,median_ms,min_ms,max_ms,"
            << "updates_per_second,checksum,openmp_enabled\n";

        output << std::fixed << std::setprecision(10);
        std::cout << std::fixed << std::setprecision(8);

        std::vector<std::size_t> sizes{
            1, 10, 100, 1000, 10000, 50000, 100000
        };

        sizes.erase(
            std::remove_if(
                sizes.begin(),
                sizes.end(),
                [&](std::size_t value) {
                    return value > options.max_tracks;
                }
            ),
            sizes.end()
        );

        if (sizes.empty() || sizes.back() != options.max_tracks) {
            sizes.push_back(options.max_tracks);
        }

        std::sort(sizes.begin(), sizes.end());
        sizes.erase(
            std::unique(sizes.begin(), sizes.end()),
            sizes.end()
        );

        const bool openmp_enabled =
            original_batch_openmp_available();

        std::cout << "===== ORIGINAL LKF CPU BATCH BENCHMARK =====\n";
        std::cout << "Workers requested: " << options.workers << '\n';
        std::cout << "Warm-ups: " << options.warmups << '\n';
        std::cout << "Repetitions: " << options.repetitions << '\n';
        std::cout << "OpenMP available: "
                  << (openmp_enabled ? "yes" : "no") << '\n';

        for (std::size_t count : sizes) {
            const auto initial = make_tracks(count);
            const auto measurements = make_measurements(count);

            auto reference = initial;

            for (std::size_t i = 0; i < reference.size(); ++i) {
                if (!original_sequential_step(
                    reference[i], measurements[i], parameters)) {
                    throw std::runtime_error(
                        "Sequential reference generation failed."
                    );
                }
            }

            const auto sequential = measure(
                initial,
                reference,
                measurements,
                parameters,
                1,
                options.warmups,
                options.repetitions,
                [](auto& tracks, const auto& m, const auto& p, std::size_t) {
                    return original_batch_sequential(tracks, m, p);
                }
            );

            const auto parallel = measure(
                initial,
                reference,
                measurements,
                parameters,
                options.workers,
                options.warmups,
                options.repetitions,
                [](auto& tracks, const auto& m, const auto& p, std::size_t w) {
                    return original_batch_openmp(tracks, m, p, w);
                }
            );

            if (!close_enough(
                    sequential.checksum_value,
                    parallel.checksum_value)) {
                throw std::runtime_error(
                    "Sequential and OpenMP checksums disagree."
                );
            }

            const auto write_row = [&](const char* path, const Timing& t,
                                       std::size_t workers) {
                output
                    << count << ','
                    << workers << ','
                    << path << ','
                    << t.median_ms << ','
                    << t.minimum_ms << ','
                    << t.maximum_ms << ','
                    << t.updates_per_second << ','
                    << t.checksum_value << ','
                    << (openmp_enabled ? 1 : 0)
                    << '\n';
            };

            write_row("sequential", sequential, 1);
            write_row("openmp_static", parallel, options.workers);

            std::cout
                << "Tracks=" << count
                << " | Sequential=" << sequential.median_ms
                << " ms | OpenMP=" << parallel.median_ms
                << " ms\n";
        }

        output.close();

        if (!output) {
            throw std::runtime_error("CSV finalization failed.");
        }

        std::cout << "\n[PASS] Sequential/OpenMP numerical equivalence.\n";
        std::cout << "[PASS] Matching checksums.\n";
        std::cout << "[PASS] CSV written to: " << options.csv << '\n';

        return EXIT_SUCCESS;
    }
    catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}