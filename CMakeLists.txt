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
option(LKF_EKF_BUILD_TESTS "Build tests" OFF)
option(LKF_EKF_BUILD_BENCHMARKS "Build benchmarks" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(CompilerOptions)
include(Dependencies)
include(EnableOpenMP)
include(EnableCUDA)
include(BuildTargets)

message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")

lkf_ekf_configure_compiler()
lkf_ekf_find_dependencies()
lkf_ekf_configure_openmp()
lkf_ekf_configure_cuda()

if(LKF_EKF_BUILD_APPS)
    lkf_ekf_configure_targets()
else()
    message(STATUS "Application targets disabled until implementation sources are verified.")
endif()

message(STATUS "LKF-EKF CMake configuration completed.")
