set(EKF_UPGRADED_GPU_SOURCES
    ekf_upgraded_gpu.cu
    steps/step_01_state_prediction.cu
    steps/step_02_covariance_prediction.cu
    steps/step_03_nonlinear_measurement_prediction.cu
    steps/step_04_measurement_jacobian.cu
    steps/step_05_innovation_calculation.cu
    steps/step_06_innovation_covariance.cu
    steps/step_07_kalman_gain.cu
    steps/step_08_state_correction.cu
    steps/step_09_joseph_covariance_correction.cu
    steps/step_10_new_track_initialization.cu
)

if(CMAKE_CUDA_COMPILER)
    add_library(ekf_upgraded_gpu STATIC
        ${EKF_UPGRADED_GPU_SOURCES}
    )

    target_include_directories(ekf_upgraded_gpu
        PUBLIC
            ${PROJECT_SOURCE_DIR}/include
    )

    set_target_properties(ekf_upgraded_gpu PROPERTIES
        CUDA_STANDARD 17
        CUDA_STANDARD_REQUIRED ON
        CUDA_SEPARABLE_COMPILATION ON
        POSITION_INDEPENDENT_CODE ON
    )
endif()
