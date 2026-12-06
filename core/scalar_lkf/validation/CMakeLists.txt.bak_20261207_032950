cmake_minimum_required(VERSION 3.20)
project(scalar_lkf_validation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(
    "${CMAKE_CURRENT_LIST_DIR}/.."
    "${CMAKE_CURRENT_BINARY_DIR}/scalar_lkf"
)

add_executable(scalar_lkf_validation
    main.cpp
    test_prediction.cpp
    test_covariance_prediction.cpp
    test_covariance_symmetry.cpp
    test_measurement_correction.cpp
    test_prediction_only.cpp
    test_randomized_equivalence.cpp
    test_invalid_dt.cpp
    test_invalid_measurement_variance.cpp
    test_singular_innovation.cpp
    test_failure_preserves_output.cpp
)

target_link_libraries(scalar_lkf_validation PRIVATE scalar_lkf)

enable_testing()
add_test(NAME scalar_lkf_validation COMMAND scalar_lkf_validation)