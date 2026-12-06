#include "lkf/filter.hpp"
#include <cmath>
#include <iostream>

using namespace reference_lkf;

int main() {
    Track t{};
    for (int i = 0; i < 6; ++i)
        t.P[i*6+i] = 1.0;

    t.x = {0,0,0,1,2,3};

    Parameters p;
    p.dt = 0.1;
    p.acceleration_variance = 0.01;
    p.measurement_variance = 0.1;

    Measurement z = {0.11,0.22,0.33};

    Result r = step(t,z,true,p);
    if (!r.success || !r.measurement_used) return 1;

    if (std::abs(r.track.x[0] - 0.11) > 0.02) return 2;
    if (std::abs(r.track.x[1] - 0.22) > 0.02) return 3;

    Result prediction = step(t,z,false,p);
    if (!prediction.success || prediction.measurement_used) return 4;

    for (double v : prediction.track.P)
        if (!std::isfinite(v)) return 5;

    Track inputs[2] = {t,t};
    Measurement measurements[2] = {z,z};
    bool valid[2] = {true,false};
    Track outputs[2]{};

    if (!batch(inputs,measurements,valid,outputs,2,p)) return 6;

    std::cout << "ALL REFERENCE LKF TESTS PASSED\n";
    return 0;
}