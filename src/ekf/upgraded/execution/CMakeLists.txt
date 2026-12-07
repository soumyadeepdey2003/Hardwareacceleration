add_library(ekf_upgraded_execution STATIC
    ekf_execution.cpp
)

target_include_directories(ekf_upgraded_execution
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(ekf_upgraded_execution
    PUBLIC cxx_std_17
)

target_link_libraries(ekf_upgraded_execution
    PUBLIC ekf_upgraded_cpu
)
