cmake_minimum_required(VERSION 3.24)

project(LKF_EKF_Research
    VERSION 1.0.0
    DESCRIPTION "Modular LKF and EKF CPU-GPU heterogeneous tracking research"
    LANGUAGES C CXX
)

# ------------------------------------------------------------
# Language configuration
# ------------------------------------------------------------

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ------------------------------------------------------------
# Build options
# ------------------------------------------------------------

option(KF_ENABLE_OPENMP "Enable OpenMP CPU parallelism" ON)
option(KF_ENABLE_CUDA "Enable NVIDIA CUDA components" OFF)
option(KF_BUILD_TESTS "Build project tests" OFF)
option(KF_BUILD_DETECTION "Build the computer vision detection module" OFF)

# ------------------------------------------------------------
# Compiler warnings
# ------------------------------------------------------------

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ------------------------------------------------------------
# Include directories
# ------------------------------------------------------------

include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/detection/include
)

# ------------------------------------------------------------
# OpenMP
# ------------------------------------------------------------

if(KF_ENABLE_OPENMP)
    find_package(OpenMP QUIET)

    if(OpenMP_CXX_FOUND)
        message(STATUS "OpenMP support enabled")
    else()
        message(WARNING "OpenMP was not found. CPU parallel targets may be unavailable.")
    endif()
endif()

# ------------------------------------------------------------
# CUDA
# ------------------------------------------------------------

if(KF_ENABLE_CUDA)
    include(CheckLanguage)
    check_language(CUDA)

    if(CMAKE_CUDA_COMPILER)
        enable_language(CUDA)
        find_package(CUDAToolkit REQUIRED)

        set(CMAKE_CUDA_STANDARD 17)
        set(CMAKE_CUDA_STANDARD_REQUIRED ON)

        message(STATUS "CUDA compiler: ${CMAKE_CUDA_COMPILER}")
    else()
        message(FATAL_ERROR
            "CUDA was requested, but no CUDA compiler was found."
        )
    endif()
endif()

# ------------------------------------------------------------
# Common CPU library
# ------------------------------------------------------------

file(GLOB_RECURSE COMMON_CPU_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/common/*.cpp"
)

if(COMMON_CPU_SOURCES)
    add_library(kf_common STATIC ${COMMON_CPU_SOURCES})

    target_include_directories(kf_common PUBLIC
        "${PROJECT_SOURCE_DIR}/include"
    )
endif()

# ------------------------------------------------------------
# LKF CPU implementations
# Original and upgraded remain separate.
# ------------------------------------------------------------

foreach(VARIANT IN ITEMS original upgraded)

    file(GLOB_RECURSE LKF_CPU_SOURCES CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/src/lkf/${VARIANT}/cpu/*.cpp"
    )

    # KF_LKF_ORIGINAL_CANONICAL_STEP_SOURCES
    # Numbered step_*.cpp files are the canonical stage implementations.
    list(FILTER LKF_CPU_SOURCES EXCLUDE REGEX
        "(^|.*/)src/lkf/original/cpu/steps/(state_prediction|covariance_prediction|innovation|innovation_covariance|kalman_gain|state_correction|joseph_covariance_correction)\\.cpp$")
    if(LKF_CPU_SOURCES)
        set(TARGET_NAME "lkf_${VARIANT}_cpu")

        add_library(${TARGET_NAME} STATIC ${LKF_CPU_SOURCES})

        target_include_directories(${TARGET_NAME} PUBLIC
            "${PROJECT_SOURCE_DIR}/include"
        )

        if(TARGET kf_common)
            target_link_libraries(${TARGET_NAME} PUBLIC kf_common)
        endif()

        if(OpenMP_CXX_FOUND)
            target_link_libraries(${TARGET_NAME} PUBLIC OpenMP::OpenMP_CXX)
        endif()
    endif()

endforeach()

# ------------------------------------------------------------
# EKF CPU implementations
# Original and upgraded remain separate.
# ------------------------------------------------------------

foreach(VARIANT IN ITEMS original upgraded)

    file(GLOB_RECURSE EKF_CPU_SOURCES CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/src/ekf/${VARIANT}/cpu/*.cpp"
    )

    if(EKF_CPU_SOURCES)
        set(TARGET_NAME "ekf_${VARIANT}_cpu")

        add_library(${TARGET_NAME} STATIC ${EKF_CPU_SOURCES})

        target_include_directories(${TARGET_NAME} PUBLIC
            "${PROJECT_SOURCE_DIR}/include"
        )

        if(TARGET kf_common)
            target_link_libraries(${TARGET_NAME} PUBLIC kf_common)
        endif()

        if(OpenMP_CXX_FOUND)
            target_link_libraries(${TARGET_NAME} PUBLIC OpenMP::OpenMP_CXX)
        endif()
    endif()

endforeach()

# ------------------------------------------------------------
# Adaptive execution and calibration
# ------------------------------------------------------------

file(GLOB_RECURSE ADAPTIVE_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/adaptive/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/calibration/*.cpp"
)

if(ADAPTIVE_SOURCES)
    add_library(kf_adaptive STATIC ${ADAPTIVE_SOURCES})

    target_include_directories(kf_adaptive PUBLIC
        "${PROJECT_SOURCE_DIR}/include"
    )

    if(TARGET kf_common)
        target_link_libraries(kf_adaptive PUBLIC kf_common)
    endif()
endif()

# ------------------------------------------------------------
# Optional CUDA libraries
# ------------------------------------------------------------

if(KF_ENABLE_CUDA)

    foreach(VARIANT IN ITEMS original upgraded)

        file(GLOB_RECURSE LKF_GPU_SOURCES CONFIGURE_DEPENDS
            "${PROJECT_SOURCE_DIR}/src/lkf/${VARIANT}/gpu/*.cu"
        )

        if(LKF_GPU_SOURCES)
            add_library("lkf_${VARIANT}_gpu" STATIC ${LKF_GPU_SOURCES})

            target_include_directories("lkf_${VARIANT}_gpu" PUBLIC
                "${PROJECT_SOURCE_DIR}/include"
            )

            target_link_libraries("lkf_${VARIANT}_gpu" PUBLIC
                CUDA::cudart
            )

            set_target_properties("lkf_${VARIANT}_gpu" PROPERTIES
                CUDA_SEPARABLE_COMPILATION ON
            )
        endif()

        file(GLOB_RECURSE EKF_GPU_SOURCES CONFIGURE_DEPENDS
            "${PROJECT_SOURCE_DIR}/src/ekf/${VARIANT}/gpu/*.cu"
        )

        if(EKF_GPU_SOURCES)
            add_library("ekf_${VARIANT}_gpu" STATIC ${EKF_GPU_SOURCES})

            target_include_directories("ekf_${VARIANT}_gpu" PUBLIC
                "${PROJECT_SOURCE_DIR}/include"
            )

            target_link_libraries("ekf_${VARIANT}_gpu" PUBLIC
                CUDA::cudart
            )

            set_target_properties("ekf_${VARIANT}_gpu" PROPERTIES
                CUDA_SEPARABLE_COMPILATION ON
            )
        endif()

    endforeach()

endif()

# ------------------------------------------------------------
# Optional detection module
# ------------------------------------------------------------

if(KF_BUILD_DETECTION)
    find_package(OpenCV REQUIRED)

    file(GLOB_RECURSE DETECTION_SOURCES CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/detection/src/*.cpp"
    )

    if(DETECTION_SOURCES)
        add_library(kf_detection STATIC ${DETECTION_SOURCES})

        target_include_directories(kf_detection PUBLIC
            "${PROJECT_SOURCE_DIR}/detection/include"
        )

        target_link_libraries(kf_detection PUBLIC ${OpenCV_LIBS})
    endif()
endif()

# ------------------------------------------------------------
# Optional tests
# ------------------------------------------------------------

if(KF_BUILD_TESTS)
    enable_testing()
    message(STATUS "Test infrastructure enabled; test targets will be added in a later stage.")
endif()

# ------------------------------------------------------------
# Build summary
# ------------------------------------------------------------

message(STATUS "------------------------------------------")
message(STATUS "LKF-EKF Research Project Configuration")
message(STATUS "------------------------------------------")
message(STATUS "Project directory: ${PROJECT_SOURCE_DIR}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "OpenMP requested: ${KF_ENABLE_OPENMP}")
message(STATUS "CUDA requested: ${KF_ENABLE_CUDA}")
message(STATUS "Tests requested: ${KF_BUILD_TESTS}")
message(STATUS "Detection requested: ${KF_BUILD_DETECTION}")
message(STATUS "------------------------------------------")
