cmake_minimum_required(VERSION 3.20)
project(reference_lkf LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(reference_lkf
    src/matrix.cpp
    src/predict.cpp
    src/update.cpp
    src/filter.cpp
)

target_include_directories(reference_lkf PUBLIC include)

if(MSVC)
    target_compile_options(reference_lkf PRIVATE /W4 /permissive-)
else()
    target_compile_options(reference_lkf PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(test_reference_lkf tests/test_lkf.cpp)
target_link_libraries(test_reference_lkf PRIVATE reference_lkf)

enable_testing()
add_test(NAME reference_lkf_tests COMMAND test_reference_lkf)