set(UPGRADED_EKF_CPU_SOURCES
    ekf_upgraded_cpu.cpp
    ekf_upgraded_cpu_parallel.cpp
    ekf_upgraded_cpu_sequential.cpp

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
    ${UPGRADED_EKF_CPU_SOURCES}
)

target_include_directories(ekf_upgraded_cpu
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(ekf_upgraded_cpu PUBLIC cxx_std_17)

if(OpenMP_CXX_FOUND)
    target_link_libraries(ekf_upgraded_cpu
        PUBLIC OpenMP::OpenMP_CXX
    )
endif()

set_target_properties(ekf_upgraded_cpu PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
