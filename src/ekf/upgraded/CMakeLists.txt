add_subdirectory(cpu)
add_subdirectory(execution)

add_library(ekf_upgraded INTERFACE)

target_link_libraries(ekf_upgraded
    INTERFACE
        ekf_upgraded_cpu
        ekf_upgraded_execution
)

target_include_directories(ekf_upgraded
    INTERFACE
        ${PROJECT_SOURCE_DIR}/include
)
