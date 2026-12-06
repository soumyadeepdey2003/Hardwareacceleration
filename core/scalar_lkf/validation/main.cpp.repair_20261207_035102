#include "test_support.hpp"


bool test_zero_velocity();
bool test_negative_dt();
bool test_zero_dt();
bool test_nonfinite_state();
bool test_nonfinite_covariance();
bool test_measurement_validity();
bool test_finite_output();
bool test_state_transition();
bool test_covariance_finite();
bool test_prediction_determinism();
bool test_invalid_acceleration_variance();
int main() {
    struct Test { const char* name; bool (*run)(); };
    const Test tests[] = {
        {"State prediction",test_prediction},
        {"Covariance prediction",test_covariance_prediction},
        {"Covariance symmetry",test_covariance_symmetry},
        {"Measurement correction",test_measurement_correction},
        {"Prediction-only update",test_prediction_only},
        {"Randomized equivalence (500 cases)",test_randomized_equivalence},
        {"Invalid dt rejection",test_invalid_dt},
        {"Invalid measurement variance",test_invalid_measurement_variance},
        {"Singular innovation rejection",test_singular_innovation},
        {"Output preservation",test_failure_preserves_output}
    
        {"Zero velocity", test_zero_velocity},
        {"Negative dt rejection", test_negative_dt},
        {"Zero dt rejection", test_zero_dt},
        {"Non-finite state rejection", test_nonfinite_state},
        {"Non-finite covariance rejection", test_nonfinite_covariance},
        {"Measurement validity handling", test_measurement_validity},
        {"Finite output", test_finite_output},
        {"State transition", test_state_transition},
        {"Finite covariance", test_covariance_finite},
        {"Prediction determinism", test_prediction_determinism},
        {"Invalid acceleration variance", test_invalid_acceleration_variance},};

    int failed=0;
    for(const auto& test:tests) {
        const bool ok=test.run();
        std::cout<<(ok?"[PASS] ":"[FAIL] ")<<test.name<<"\n";
        if(!ok) ++failed;
    }
    std::cout<<"\nPassed: "<<(10-failed)<<"/10\n";
    return failed==0?0:1;
}