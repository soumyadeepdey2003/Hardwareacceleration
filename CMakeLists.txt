cmake_minimum_required(VERSION 3.20)
project(LKF_EKF_AcceleratedTracking LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LKF_EKF_ENABLE_CUDA "Enable CUDA GPU acceleration targets" ON)
option(LKF_EKF_ENABLE_OPENMP "Enable OpenMP CPU parallelism" ON)

if(LKF_EKF_ENABLE_CUDA)
    include(CheckLanguage)
    check_language(CUDA)
    if(CMAKE_CUDA_COMPILER)
        enable_language(CUDA)
find_package(CUDAToolkit REQUIRED)
include_directories(${CUDAToolkit_INCLUDE_DIRS})
        set(CMAKE_CUDA_STANDARD 17)
        set(CMAKE_CUDA_STANDARD_REQUIRED ON)
        set(LKF_EKF_HAS_CUDA TRUE)
        add_compile_definitions(LKF_EKF_HAS_CUDA=1)
    else()
        message(WARNING "CUDA compiler not found; building CPU-only targets.")
        set(LKF_EKF_HAS_CUDA FALSE)
    endif()
else()
    set(LKF_EKF_HAS_CUDA FALSE)
endif()

if(LKF_EKF_ENABLE_OPENMP)
    find_package(OpenMP)
endif()

if(MSVC)
    add_compile_options(
        $<$<COMPILE_LANGUAGE:CXX>:/W4>
        $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<NOT:$<CONFIG:Debug>>>:/O2>
    )
else()
    add_compile_options(
        $<$<COMPILE_LANGUAGE:CXX>:-Wall>
        $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
        $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<NOT:$<CONFIG:Debug>>>:-O3>
    )
endif()

# ------------------------------------------------------------------------------
# Core Libraries
# ------------------------------------------------------------------------------
file(GLOB_RECURSE CORE_CPP_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/common/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/lkf/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ekf/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/calibration/*.cpp"
)

if(LKF_EKF_HAS_CUDA)
    file(GLOB_RECURSE CORE_CU_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/lkf/*.cu"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/ekf/*.cu"
    )
    add_library(kf_core STATIC ${CORE_CPP_SOURCES} ${CORE_CU_SOURCES})
    set_target_properties(kf_core PROPERTIES CUDA_SEPARABLE_COMPILATION ON)
else()
    list(FILTER CORE_CPP_SOURCES EXCLUDE REGEX "src/lkf/original/cpu/steps/[^/]+\\.cpp$")
file(GLOB LKF_STEP_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/lkf/original/cpu/steps/step_*.cpp")
list(APPEND CORE_CPP_SOURCES ${LKF_STEP_FILES})
add_library(kf_core STATIC ${CORE_CPP_SOURCES})
endif()

target_include_directories(kf_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(kf_core PUBLIC CUDA::cudart OpenMP::OpenMP_CXX)
endif()

# ------------------------------------------------------------------------------
# Detection Library & App
# ------------------------------------------------------------------------------
file(GLOB DETECTION_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/detection/src/*.cpp")
add_library(kf_detection STATIC ${DETECTION_SOURCES})
target_include_directories(kf_detection PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/detection/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(kf_detection PUBLIC kf_core)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/detection/apps/detection_main.cpp")
    add_executable(detection_main detection/apps/detection_main.cpp)
    target_link_libraries(detection_main PRIVATE kf_detection kf_core)
endif()

# ------------------------------------------------------------------------------
# 14 Standalone Filter & Adaptive Applications (apps/*)
# ------------------------------------------------------------------------------
set(CPP_APP_TARGETS
    "lkf_original_cpu_sequential:apps/lkf/original/lkf_original_cpu_sequential.cpp"
    "lkf_original_cpu_parallel:apps/lkf/original/lkf_original_cpu_parallel.cpp"
    "lkf_upgraded_cpu_sequential:apps/lkf/upgraded/lkf_upgraded_cpu_sequential.cpp"
    "lkf_upgraded_cpu_parallel:apps/lkf/upgraded/lkf_upgraded_cpu_parallel.cpp"
    "ekf_original_cpu_sequential:apps/ekf/original/ekf_original_cpu_sequential.cpp"
    "ekf_original_cpu_parallel:apps/ekf/original/ekf_original_cpu_parallel.cpp"
    "ekf_upgraded_cpu_sequential:apps/ekf/upgraded/ekf_upgraded_cpu_sequential.cpp"
    "ekf_upgraded_cpu_parallel:apps/ekf/upgraded/ekf_upgraded_cpu_parallel.cpp"
    "lkf_adaptive:apps/adaptive/lkf_adaptive.cpp"
    "ekf_adaptive:apps/adaptive/ekf_adaptive.cpp"
)

foreach(entry ${CPP_APP_TARGETS})
    string(REPLACE ":" ";" pair ${entry})
    list(GET pair 0 tgt)
    list(GET pair 1 src)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
        add_executable(${tgt} ${src})
        target_link_libraries(${tgt} PRIVATE kf_core)
    endif()
endforeach()

if(LKF_EKF_HAS_CUDA)
    set(CUDA_APP_TARGETS
        "lkf_original_gpu:apps/lkf/original/lkf_original_gpu.cu"
        "lkf_upgraded_gpu:apps/lkf/upgraded/lkf_upgraded_gpu.cu"
        "ekf_original_gpu:apps/ekf/original/ekf_original_gpu.cu"
        "ekf_upgraded_gpu:apps/ekf/upgraded/ekf_upgraded_gpu.cu"
    )
    foreach(entry ${CUDA_APP_TARGETS})
        string(REPLACE ":" ";" pair ${entry})
        list(GET pair 0 tgt)
        list(GET pair 1 src)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
            add_executable(${tgt} ${src})
            target_link_libraries(${tgt} PRIVATE kf_core)
        endif()
    endforeach()
endif()

# ------------------------------------------------------------------------------
# Benchmark Executables (benchmarks/*)
# ------------------------------------------------------------------------------
set(BENCHMARK_TARGETS
    "run_all_benchmarks:benchmarks/run_all_benchmarks.cpp"
    "cpu_calibration:benchmarks/calibration/cpu_calibration.cpp"
    "transfer_measurement:benchmarks/calibration/transfer_measurement.cpp"
    "crossover_measurement:benchmarks/calibration/crossover_measurement.cpp"
    "calibration_main:benchmarks/calibration/calibration_main.cpp"
    "lkf_benchmark:benchmarks/lkf/lkf_benchmark.cpp"
    "ekf_benchmark:benchmarks/ekf/ekf_benchmark.cpp"
    "adaptive_benchmark:benchmarks/adaptive/adaptive_benchmark.cpp"
    "operation_dag_benchmark:benchmarks/common/operation_dag_benchmark.cpp"
    "ready_queue_scheduler_benchmark:benchmarks/common/ready_queue_scheduler_benchmark.cpp"
)

if(LKF_EKF_HAS_CUDA)
    list(APPEND BENCHMARK_TARGETS
        
    )
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks/calibration/gpu_calibration.cu")
        add_executable(gpu_calibration benchmarks/calibration/gpu_calibration.cu)
        target_link_libraries(gpu_calibration PRIVATE kf_core)
    endif()
endif()

foreach(entry ${BENCHMARK_TARGETS})
    string(REPLACE ":" ";" pair ${entry})
    list(GET pair 0 tgt)
    list(GET pair 1 src)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
        add_executable(${tgt} ${src})
        target_link_libraries(${tgt} PRIVATE kf_core)
    endif()
endforeach()

# ------------------------------------------------------------------------------
# Verification & Accuracy Test Suites (CTest)
# ------------------------------------------------------------------------------
enable_testing()

set(TEST_TARGETS
    "test_all_variants:tests/test_all_variants.cpp"
    "test_detection_pipeline:tests/test_detection_pipeline.cpp"
    "test_adaptive_dispatcher:tests/test_adaptive_dispatcher.cpp"
    "test_tracking_accuracy:tests/test_tracking_accuracy.cpp"
)

if(LKF_EKF_HAS_CUDA)
    list(APPEND TEST_TARGETS
        "test_ekf_gpu_interface:tests/ekf/original/test_ekf_gpu_interface.cpp"
        "test_ekf_gpu_device:tests/ekf/original/test_ekf_gpu_device.cu"
    )
endif()

foreach(entry ${TEST_TARGETS})
    string(REPLACE ":" ";" pair ${entry})
    list(GET pair 0 tgt)
    list(GET pair 1 src)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
        add_executable(${tgt} ${src})
        target_link_libraries(${tgt} PRIVATE kf_core kf_detection)
        add_test(NAME ${tgt} COMMAND ${tgt} WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
endforeach()

file(GLOB ADAPTIVE_SRCS CONFIGURE_DEPENDS "src/adaptive/*.cpp")
add_executable(scale_10_crore_benchmark benchmarks/scale_10_crore_benchmark.cu ${ADAPTIVE_SRCS})
target_link_libraries(scale_10_crore_benchmark PRIVATE kf_core OpenMP::OpenMP_CXX)

if(NOT TARGET kitti_realtime_lkf_eval)
    file(GLOB ADAPTIVE_EVAL_SRCS CONFIGURE_DEPENDS "src/adaptive/*.cpp")
    add_executable(kitti_realtime_lkf_eval benchmarks/kitti_realtime_lkf_eval.cpp ${ADAPTIVE_EVAL_SRCS})
    target_include_directories(kitti_realtime_lkf_eval PRIVATE include detection/include)
    target_link_libraries(kitti_realtime_lkf_eval PRIVATE
        "${CMAKE_BINARY_DIR}/CMakeFiles/scale_10_crore_benchmark.dir/cmake_device_link.o"
        kf_detection kf_core OpenMP::OpenMP_CXX CUDA::cudart)
endif()

if(NOT TARGET kitti_multiscale_and_live_tracker)
    add_executable(kitti_multiscale_and_live_tracker benchmarks/kitti_multiscale_and_live_tracker.cpp)
    target_include_directories(kitti_multiscale_and_live_tracker PRIVATE include detection/include)
    target_link_libraries(kitti_multiscale_and_live_tracker PRIVATE
        "${CMAKE_BINARY_DIR}/CMakeFiles/scale_10_crore_benchmark.dir/cmake_device_link.o"
        kf_detection kf_core OpenMP::OpenMP_CXX CUDA::cudart)
endif()
