#include "lkf/original/lkf_original.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"
#include "ekf/original/ekf_original.hpp"
#include "ekf/upgraded/ekf_upgraded.hpp"

#include <cmath>
#include <iostream>
#include <random>

int main() {
    constexpr int kSteps = 100;
    constexpr double dt = 0.05;
    constexpr double sigma_a = 1.0;
    constexpr double pos_noise_std = 0.35;
    constexpr double range_noise_std = 0.40;
    constexpr double angle_noise_std = 0.002;

    std::mt19937 rng(42);
    std::normal_distribution<double> n_pos(0.0, pos_noise_std);
    std::normal_distribution<double> n_rng(0.0, range_noise_std);
    std::normal_distribution<double> n_ang(0.0, angle_noise_std);

    // True initial state: 3D target with gentle sinusoidal acceleration
    double tx = 200.0, ty = -100.0, tz = 50.0;
    double tvx = 15.0, tvy = 8.0, tvz = 2.0;

    kf::lkf::upgraded::Track lkf_t{};
    lkf_t.state.x = {tx, ty, tz, tvx, tvy, tvz};
    lkf_t.covariance.A = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    lkf_t.covariance.D = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};

    kf::common::EkfTrack ekf_t{};
    ekf_t.state.value = lkf_t.state.x;
    ekf_t.covariance = lkf_t.covariance;

    const kf::lkf::upgraded::Parameters lkf_p{dt, sigma_a};
    const kf::ekf::upgraded::Parameters ekf_p{dt, sigma_a};

    double raw_sq_err = 0.0;
    double lkf_sq_err = 0.0;
    double ekf_sq_err = 0.0;

    for (int step = 0; step < kSteps; ++step) {
        const double t = step * dt;
        const double ax = 0.8 * std::sin(0.5 * t);
        const double ay = 0.8 * std::cos(0.5 * t);
        const double az = 0.2 * std::sin(0.3 * t);

        tx += tvx * dt + 0.5 * ax * dt * dt;
        ty += tvy * dt + 0.5 * ay * dt * dt;
        tz += tvz * dt + 0.5 * az * dt * dt;
        tvx += ax * dt;
        tvy += ay * dt;
        tvz += az * dt;

        // Cartesian measurement for LKF
        kf::LkfMeasurement zm{};
        zm.position = {tx + n_pos(rng), ty + n_pos(rng), tz + n_pos(rng)};
        const double pv = pos_noise_std * pos_noise_std;
        zm.R = {pv, 0.0, 0.0, 0.0, pv, 0.0, 0.0, 0.0, pv};

        const double dx_raw = zm.position[0] - tx;
        const double dy_raw = zm.position[1] - ty;
        const double dz_raw = zm.position[2] - tz;
        raw_sq_err += dx_raw * dx_raw + dy_raw * dy_raw + dz_raw * dz_raw;

        if (!kf::lkf::upgraded::upgraded_sequential_step(lkf_t, zm, lkf_p)) {
            std::cerr << "[FAIL] LKF accuracy trajectory step failed\n";
            return 1;
        }
        const double dx_l = lkf_t.state.x[0] - tx;
        const double dy_l = lkf_t.state.x[1] - ty;
        const double dz_l = lkf_t.state.x[2] - tz;
        lkf_sq_err += dx_l * dx_l + dy_l * dy_l + dz_l * dz_l;

        // Spherical radar measurement for EKF
        const double h = std::hypot(tx, ty);
        const double r = std::hypot(h, tz);
        kf::common::EkfMeasurement em{};
        em.valid = true;
        em.value = {r + n_rng(rng), std::atan2(ty, tx) + n_ang(rng), std::atan2(tz, h) + n_ang(rng)};
        const double rv = range_noise_std * range_noise_std;
        const double av = angle_noise_std * angle_noise_std;
        em.R = {rv, 0.0, 0.0, 0.0, av, 0.0, 0.0, 0.0, av};

        if (!kf::ekf::upgraded::upgraded_sequential_step(ekf_t, em, ekf_p)) {
            std::cerr << "[FAIL] EKF accuracy trajectory step failed\n";
            return 1;
        }
        const double dx_e = ekf_t.state.value[0] - tx;
        const double dy_e = ekf_t.state.value[1] - ty;
        const double dz_e = ekf_t.state.value[2] - tz;
        ekf_sq_err += dx_e * dx_e + dy_e * dy_e + dz_e * dz_e;
    }

    const double raw_rmse = std::sqrt(raw_sq_err / kSteps);
    const double lkf_rmse = std::sqrt(lkf_sq_err / kSteps);
    const double ekf_rmse = std::sqrt(ekf_sq_err / kSteps);

    if (lkf_rmse >= raw_rmse || !std::isfinite(ekf_rmse) || ekf_rmse > 1.5) {
        std::cerr << "[FAIL] Filter RMSE did not improve over raw noise: raw="
                  << raw_rmse << " lkf=" << lkf_rmse << " ekf=" << ekf_rmse << "\n";
        return 1;
    }

    std::cout << "[PASS] 100-step 3D Trajectory RMSE verified: Raw=" << raw_rmse
              << " m | Upgraded LKF=" << lkf_rmse
              << " m | Upgraded EKF=" << ekf_rmse << " m\n";
    return 0;
}
