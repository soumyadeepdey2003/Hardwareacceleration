#include "lkf/lkf_batch_cpu.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace kf::lkf;

namespace {

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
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

        measurements[i].valid = true;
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
    Parameters parameters;
    parameters.dt = 0.02;
    parameters.acceleration_variance = 0.15;

    parameters.R = {
        0.5,   0.01,  0.005,
        0.01,  0.6,   0.008,
        0.005, 0.008, 0.7
    };

    return parameters;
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

bool unchanged(
    const std::vector<Track>& a,
    const std::vector<Track>& b)
{
    return a.size() == b.size() && equivalent(a, b);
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

void test_equivalence()
{
    const Parameters parameters = make_parameters();
    const std::vector<std::size_t> sizes{
        1, 2, 4, 8, 16, 32, 64, 128
    };
    const std::vector<std::size_t> workers{
        1, 2, 4, 8, 0
    };

    for (std::size_t count : sizes) {
        const auto initial = make_tracks(count);
        const auto measurements = make_measurements(count);

        auto reference = initial;

        for (std::size_t i = 0; i < reference.size(); ++i) {
            require(
                original_sequential_step(
                    reference[i], measurements[i], parameters
                ),
                "Reference LKF update failed."
            );
        }

        auto sequential = initial;

        require(
            original_batch_sequential(
                sequential, measurements, parameters
            ),
            "Sequential batch execution failed."
        );

        require(
            equivalent(reference, sequential),
            "Sequential batch differs from per-track reference."
        );

        require(
            finite_and_symmetric(sequential),
            "Sequential batch produced invalid covariance data."
        );

        for (std::size_t worker_count : workers) {
            auto parallel = initial;

            require(
                original_batch_openmp(
                    parallel, measurements, parameters, worker_count
                ),
                "OpenMP batch execution failed."
            );

            require(
                equivalent(reference, parallel),
                "OpenMP batch differs from sequential reference."
            );

            require(
                finite_and_symmetric(parallel),
                "OpenMP batch produced invalid covariance data."
            );
        }

        std::cout
            << "[PASS] equivalence: tracks=" << count
            << ", worker configurations=" << workers.size()
            << '\n';
    }
}

void test_transactional_failure()
{
    const Parameters parameters = make_parameters();

    auto tracks = make_tracks(16);
    const auto original = tracks;

    auto measurements = make_measurements(16);
    measurements[7].z[1] =
        std::numeric_limits<double>::quiet_NaN();

    require(
        !original_batch_sequential(tracks, measurements, parameters),
        "Sequential batch accepted a non-finite measurement."
    );

    require(
        unchanged(tracks, original),
        "Sequential batch changed input after failure."
    );

    require(
        !original_batch_openmp(tracks, measurements, parameters, 4),
        "OpenMP batch accepted a non-finite measurement."
    );

    require(
        unchanged(tracks, original),
        "OpenMP batch changed input after failure."
    );

    std::cout << "[PASS] transactional rollback after invalid measurement\n";
}

void test_size_mismatch()
{
    const Parameters parameters = make_parameters();

    auto tracks = make_tracks(4);
    const auto original = tracks;
    const auto measurements = make_measurements(3);

    require(
        !original_batch_sequential(tracks, measurements, parameters),
        "Sequential batch accepted mismatched vector sizes."
    );

    require(
        unchanged(tracks, original),
        "Size mismatch changed the original track vector."
    );

    require(
        !original_batch_openmp(tracks, measurements, parameters, 2),
        "OpenMP batch accepted mismatched vector sizes."
    );

    require(
        unchanged(tracks, original),
        "OpenMP size mismatch changed the original track vector."
    );

    std::cout << "[PASS] mismatched input sizes rejected safely\n";
}

void test_empty_batch()
{
    const Parameters parameters = make_parameters();

    std::vector<Track> tracks;
    std::vector<Measurement> measurements;

    require(
        original_batch_sequential(tracks, measurements, parameters),
        "Empty sequential batch should succeed."
    );

    require(
        original_batch_openmp(tracks, measurements, parameters, 4),
        "Empty OpenMP batch should succeed."
    );

    std::cout << "[PASS] empty batch handling\n";
}

} // namespace

int main()
{
    try {
        std::cout << "===== ORIGINAL LKF CPU BATCH TESTS =====\n";

        std::cout
            << "OpenMP available: "
            << (original_batch_openmp_available() ? "yes" : "no")
            << '\n';

        test_equivalence();
        test_transactional_failure();
        test_size_mismatch();
        test_empty_batch();

        std::cout << "\nALL ORIGINAL LKF CPU BATCH TESTS PASSED\n";
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}