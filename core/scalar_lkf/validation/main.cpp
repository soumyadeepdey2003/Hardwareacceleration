#include "test_support.hpp"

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
    };

    int failed=0;
    for(const auto& test:tests) {
        const bool ok=test.run();
        std::cout<<(ok?"[PASS] ":"[FAIL] ")<<test.name<<"\n";
        if(!ok) ++failed;
    }
    std::cout<<"\nPassed: "<<(10-failed)<<"/10\n";
    return failed==0?0:1;
}