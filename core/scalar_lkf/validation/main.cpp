#include "test_support.hpp"

#include <exception>
#include <iostream>
#include <utility>
#include <vector>

bool test_prediction();
bool test_covariance_prediction();
bool test_covariance_symmetry();
bool test_measurement_correction();
bool test_prediction_only();
bool test_randomized_equivalence();
bool test_invalid_dt();
bool test_invalid_measurement_variance();
bool test_singular_innovation();
bool test_failure_preserves_output();

int main() {
    using Test = std::pair<const char*, bool (*)()>;

    const std::vector<Test> tests = {
        {"Prediction", test_prediction},
        {"Covariance prediction", test_covariance_prediction},
        {"Covariance symmetry", test_covariance_symmetry},
        {"Measurement correction", test_measurement_correction},
        {"Prediction only", test_prediction_only},
        {"Randomized equivalence", test_randomized_equivalence},
        {"Invalid dt", test_invalid_dt},
        {"Invalid measurement variance", test_invalid_measurement_variance},
        {"Singular innovation", test_singular_innovation},
        {"Failure preserves output", test_failure_preserves_output}
    };

    int failed = 0;

    for (const auto& test : tests) {
        bool passed = false;

        try {
            passed = test.second();
        }
        catch (const std::exception& e) {
            std::cerr << "[EXCEPTION] "
                      << test.first << ": "
                      << e.what() << '\n';
        }
        catch (...) {
            std::cerr << "[EXCEPTION] "
                      << test.first << ": unknown exception\n";
        }

        std::cout << (passed ? "[PASS] " : "[FAIL] ")
                  << test.first << '\n';

        if (!passed) {
            ++failed;
        }
    }

    const int passed =
        static_cast<int>(tests.size()) - failed;

    std::cout << "\nPassed: "
              << passed << "/" << tests.size() << '\n';

    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}