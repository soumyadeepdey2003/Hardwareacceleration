cmake_minimum_required(VERSION 3.20)

if(NOT TARGET scalar_lkf)
    add_subdirectory(
        "${CMAKE_CURRENT_LIST_DIR}/.."
        "${CMAKE_CURRENT_BINARY_DIR}/scalar_lkf"
    )
endif()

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
    test_zero_velocity.cpp
    test_negative_dt.cpp
    test_zero_dt.cpp
    test_nonfinite_state.cpp
    test_nonfinite_covariance.cpp
    test_measurement_validity.cpp
    test_finite_output.cpp
    test_state_transition.cpp
    test_covariance_finite.cpp
    test_prediction_determinism.cpp
    test_invalid_acceleration_variance.cpp
)

target_link_libraries(scalar_lkf_validation PRIVATE scalar_lkf)

if(MSVC)
    target_compile_options(scalar_lkf_validation PRIVATE /W4 /permissive-)
else()
    target_compile_options(scalar_lkf_validation PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME scalar_lkf_validation COMMAND scalar_lkf_validation)