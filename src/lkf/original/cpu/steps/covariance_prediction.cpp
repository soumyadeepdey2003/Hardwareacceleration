#include "common/lkf_types.hpp"

namespace kf::lkf::original {
namespace {

constexpr int index(int row, int col) {
    return row * 3 + col;
}

// A(-)_ab = A_ab + dt*C_ab + dt*C_ba + dt^2*D_ab
//           + qpp*delta_ab
double predict_position_element(
    double a,
    double c_ab,
    double c_ba,
    double d,
    double dt,
    double dt_squared,
    double qpp,
    bool diagonal
) {
    const double dt_c_ab = dt * c_ab;
    const double dt_c_ba = dt * c_ba;
    const double dt2_d = dt_squared * d;

    const double sum_1 = a + dt_c_ab;
    const double sum_2 = sum_1 + dt_c_ba;
    const double sum_3 = sum_2 + dt2_d;

    if (diagonal) {
        return sum_3 + qpp;
    }

    return sum_3;
}

// C(-)_ab = C_ab + dt*D_ab + qpv*delta_ab
double predict_cross_element(
    double c,
    double d,
    double dt,
    double qpv,
    bool diagonal
) {
    const double dt_d = dt * d;
    const double partial = c + dt_d;

    if (diagonal) {
        return partial + qpv;
    }

    return partial;
}

// D(-)_ab = D_ab + qvv*delta_ab
double predict_velocity_element(
    double d,
    double qvv,
    bool diagonal
) {
    if (diagonal) {
        return d + qvv;
    }

    return d;
}

} // namespace

void predict_covariance(
    const LkfCovariance& previous,
    double dt,
    double acceleration_noise_std,
    LkfCovariance& predicted
) {
    // Reusable scalar coefficients from the report's process-noise model.
    const double dt_squared = dt * dt;
    const double dt_cubed = dt_squared * dt;
    const double dt_fourth = dt_squared * dt_squared;

    const double sigma_squared =
        acceleration_noise_std * acceleration_noise_std;

    const double qpp_unscaled = sigma_squared * dt_fourth;
    const double qpv_unscaled = sigma_squared * dt_cubed;
    const double qvv = sigma_squared * dt_squared;

    const double qpp = qpp_unscaled / 4.0;
    const double qpv = qpv_unscaled / 2.0;

    // Position covariance A(-): calculate six unique elements.
    predicted.A[index(0, 0)] = predict_position_element(
        previous.A[index(0, 0)],
        previous.C[index(0, 0)],
        previous.C[index(0, 0)],
        previous.D[index(0, 0)],
        dt, dt_squared, qpp, true
    );

    predicted.A[index(1, 1)] = predict_position_element(
        previous.A[index(1, 1)],
        previous.C[index(1, 1)],
        previous.C[index(1, 1)],
        previous.D[index(1, 1)],
        dt, dt_squared, qpp, true
    );

    predicted.A[index(2, 2)] = predict_position_element(
        previous.A[index(2, 2)],
        previous.C[index(2, 2)],
        previous.C[index(2, 2)],
        previous.D[index(2, 2)],
        dt, dt_squared, qpp, true
    );

    predicted.A[index(0, 1)] = predict_position_element(
        previous.A[index(0, 1)],
        previous.C[index(0, 1)],
        previous.C[index(1, 0)],
        previous.D[index(0, 1)],
        dt, dt_squared, qpp, false
    );

    predicted.A[index(0, 2)] = predict_position_element(
        previous.A[index(0, 2)],
        previous.C[index(0, 2)],
        previous.C[index(2, 0)],
        previous.D[index(0, 2)],
        dt, dt_squared, qpp, false
    );

    predicted.A[index(1, 2)] = predict_position_element(
        previous.A[index(1, 2)],
        previous.C[index(1, 2)],
        previous.C[index(2, 1)],
        previous.D[index(1, 2)],
        dt, dt_squared, qpp, false
    );

    // Reuse symmetry instead of recalculating the lower triangle.
    predicted.A[index(1, 0)] = predicted.A[index(0, 1)];
    predicted.A[index(2, 0)] = predicted.A[index(0, 2)];
    predicted.A[index(2, 1)] = predicted.A[index(1, 2)];

    // Position-velocity cross covariance C(-): all nine elements.
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            const bool diagonal = (row == col);
            const int i = index(row, col);

            predicted.C[i] = predict_cross_element(
                previous.C[i],
                previous.D[i],
                dt,
                qpv,
                diagonal
            );
        }
    }

    // Velocity covariance D(-): calculate six unique elements.
    predicted.D[index(0, 0)] = predict_velocity_element(
        previous.D[index(0, 0)], qvv, true
    );

    predicted.D[index(1, 1)] = predict_velocity_element(
        previous.D[index(1, 1)], qvv, true
    );

    predicted.D[index(2, 2)] = predict_velocity_element(
        previous.D[index(2, 2)], qvv, true
    );

    predicted.D[index(0, 1)] = predict_velocity_element(
        previous.D[index(0, 1)], qvv, false
    );

    predicted.D[index(0, 2)] = predict_velocity_element(
        previous.D[index(0, 2)], qvv, false
    );

    predicted.D[index(1, 2)] = predict_velocity_element(
        previous.D[index(1, 2)], qvv, false
    );

    predicted.D[index(1, 0)] = predicted.D[index(0, 1)];
    predicted.D[index(2, 0)] = predicted.D[index(0, 2)];
    predicted.D[index(2, 1)] = predicted.D[index(1, 2)];
}

} // namespace kf::lkf::original
