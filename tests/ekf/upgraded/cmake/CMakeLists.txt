cmake_minimum_required(VERSION 3.20)

project(UpgradedEKFValidation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenMP)

set(PROJECT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../")

set(EKF_CPU_SOURCES
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/ekf_upgraded_cpu.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/ekf_upgraded_cpu_sequential.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/ekf_upgraded_cpu_parallel.cpp"

    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_01_state_prediction.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_02_covariance_prediction.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_03_nonlinear_measurement_prediction.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_04_measurement_jacobian.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_05_innovation_calculation.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_06_innovation_covariance.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_07_kalman_gain.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_08_state_correction.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_09_joseph_covariance_correction.cpp"
    "${PROJECT_ROOT}/src/ekf/upgraded/cpu/steps/step_10_new_track_initialization.cpp"
)

add_library(upgraded_ekf_cpu STATIC ${EKF_CPU_SOURCES})

target_include_directories(upgraded_ekf_cpu PUBLIC
    "${PROJECT_ROOT}/include"
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(upgraded_ekf_cpu PUBLIC OpenMP::OpenMP_CXX)
endif()

enable_testing()

set(EKF_TESTS
    test_upgraded_cpu_stages
    test_upgraded_invalid_input
    test_upgraded_sequential
    test_upgraded_parallel
    test_upgraded_invalid_measurement
    test_upgraded_empty_batch
)

foreach(TEST_NAME IN LISTS EKF_TESTS)

    add_executable(${TEST_NAME}
        "${PROJECT_ROOT}/tests/ekf/upgraded/${TEST_NAME}.cpp"
    )

    target_link_libraries(${TEST_NAME} PRIVATE upgraded_ekf_cpu)

    add_test(
        NAME ${TEST_NAME}
        COMMAND ${TEST_NAME}
    )

endforeach()
