#include "lkf/lkf_original_cpu.hpp"

#include <cmath>

namespace kf::lkf::original::cpu {

namespace {

bool finite_vector(const Vector6& value) {
    for (double x : value) {
        if (!std::isfinite(x)) return false;
    }
    return true;
}

bool finite_matrix(const Matrix3& value) {
    for (double x : value) {
        if (!std::isfinite(x)) return false;
    }
    return true;
}

bool finite_covariance(const Covariance& p) {
    return finite_matrix(p.A)
        && finite_matrix(p.C)
        && finite_matrix(p.D);
}

} // namespace

bool predict_state(
    const State& previous,
    double dt,
    State& predicted
) {
    if (!finite_vector(previous.value) ||
        !std::isfinite(dt) || dt < 0.0) {
        return false;
    }

    State result = previous;

    for (std::size_t i = 0; i < 3; ++i) {
        result.value[i] =
            previous.value[i] + dt * previous.value[i + 3];
    }

    if (!finite_vector(result.value)) return false;

    predicted = result;
    return true;
}

bool predict_covariance(
    const Covariance& previous,
    const FilterParameters& parameters,
    Covariance& predicted
) {
    const double dt = parameters.dt;
    const double noise = parameters.acceleration_noise_std;

    if (!finite_covariance(previous) ||
        !std::isfinite(dt) || dt < 0.0 ||
        !std::isfinite(noise) || noise < 0.0) {
        return false;
    }

    const double variance = noise * noise;
    const double dt2 = dt * dt;
    const double dt3 = dt2 * dt;
    const double dt4 = dt2 * dt2;

    const double qpp = variance * dt4 * 0.25;
    const double qpv = variance * dt3 * 0.5;
    const double qvv = variance * dt2;

    if (!std::isfinite(qpp) ||
        !std::isfinite(qpv) ||
        !std::isfinite(qvv)) {
        return false;
    }

    Covariance result{};

    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            const std::size_t k = 3 * i + j;

            const double delta = (i == j) ? 1.0 : 0.0;

            result.A[k] =
                previous.A[k]
                + dt * (previous.C[k] + previous.C[3 * j + i])
                + dt2 * previous.D[k]
                + qpp * delta;

            result.C[k] =
                previous.C[k]
                + dt * previous.D[k]
                + qpv * delta;

            result.D[k] =
                previous.D[k]
                + qvv * delta;
        }
    }

    if (!finite_covariance(result)) return false;

    predicted = result;
    return true;
}

bool calculate_innovation(
    const State& predicted,
    const Measurement& measurement,
    Innovation& innovation
) {
    if (!finite_vector(predicted.value)) return false;

    Innovation result{};

    for (std::size_t i = 0; i < 3; ++i) {
        if (!std::isfinite(measurement.position[i])) {
            return false;
        }

        result.value[i] =
            measurement.position[i] - predicted.value[i];
    }

    innovation = result;
    return true;
}

} // namespace kf::lkf::original::cpu