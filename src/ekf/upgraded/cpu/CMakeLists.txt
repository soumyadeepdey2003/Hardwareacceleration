set(EKF_UPGRADED_CPU_SOURCES

    ekf_upgraded_cpu.cpp
    ekf_upgraded_cpu_sequential.cpp
    ekf_upgraded_cpu_parallel.cpp

    steps/step_01_state_prediction.cpp
    steps/step_02_covariance_prediction.cpp
    steps/step_03_nonlinear_measurement_prediction.cpp
    steps/step_04_measurement_jacobian.cpp
    steps/step_05_innovation_calculation.cpp
    steps/step_06_innovation_covariance.cpp
    steps/step_07_kalman_gain.cpp
    steps/step_08_state_correction.cpp
    steps/step_09_joseph_covariance_correction.cpp
    steps/step_10_new_track_initialization.cpp
)

add_library(ekf_upgraded_cpu STATIC
    ${EKF_UPGRADED_CPU_SOURCES}
)

target_include_directories(ekf_upgraded_cpu
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(ekf_upgraded_cpu
    PUBLIC cxx_std_17
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(ekf_upgraded_cpu
        PUBLIC OpenMP::OpenMP_CXX
    )
endif()

if(MSVC)
    target_compile_options(ekf_upgraded_cpu
        PRIVATE /W4
    )
else()
    target_compile_options(ekf_upgraded_cpu
        PRIVATE -Wall -Wextra -Wpedantic
    )
endif()
