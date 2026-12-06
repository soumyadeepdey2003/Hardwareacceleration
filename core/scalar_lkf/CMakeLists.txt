cmake_minimum_required(VERSION 3.20)
project(scalar_lkf LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../reference_lkf"
    "${CMAKE_CURRENT_BINARY_DIR}/reference_lkf"
)

add_library(scalar_lkf
    src/detail.cpp
    src/predict.cpp
    src/update.cpp
    src/filter.cpp
)

target_include_directories(scalar_lkf PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../reference_lkf/include"
)

target_link_libraries(scalar_lkf PUBLIC reference_lkf)

if(MSVC)
    target_compile_options(scalar_lkf PRIVATE /W4 /permissive-)
else()
    target_compile_options(scalar_lkf PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(test_scalar_lkf tests/test_scalar_lkf.cpp)
target_link_libraries(test_scalar_lkf PRIVATE scalar_lkf)

enable_testing()
add_test(NAME scalar_lkf_comparison COMMAND test_scalar_lkf)