cmake_minimum_required(VERSION 3.24)

project(LKF_EKF
    VERSION 1.0.0
    DESCRIPTION "Lightweight Linear and Extended Kalman Filter Research Project"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LKF_EKF_ENABLE_OPENMP "Enable OpenMP when available" ON)
option(LKF_EKF_ENABLE_CUDA "Enable CUDA when available" ON)
option(LKF_EKF_BUILD_APPS "Build application targets when sources are ready" OFF)
option(LKF_EKF_BUILD_TESTS "Build reference and scalar LKF tests" ON)
option(LKF_EKF_BUILD_BENCHMARKS "Build benchmarks" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(CompilerOptions)
include(Dependencies)
include(EnableOpenMP)
include(EnableCUDA)
include(BuildTargets)

lkf_ekf_configure_compiler()
lkf_ekf_find_dependencies()
lkf_ekf_configure_openmp()
lkf_ekf_configure_cuda()

if(LKF_EKF_BUILD_TESTS)
    add_subdirectory(core/scalar_lkf)
    add_subdirectory(core/scalar_lkf/validation)
endif()

if(LKF_EKF_BUILD_APPS)
    lkf_ekf_configure_targets()
else()
    message(STATUS "Application targets disabled until implementation sources are verified.")
endif()

message(STATUS "LKF-EKF CMake configuration completed.")
# LKF_EKF_VALIDATION_INTEGRATED
if(LKF_EKF_BUILD_TESTS)
    enable_testing()
    add_subdirectory(core/scalar_lkf)
    add_subdirectory(core/scalar_lkf/validation)
endif()

# UPGRADED_EKF_CPU_INTEGRATION
add_subdirectory(src/ekf/upgraded)
