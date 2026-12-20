# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

cmake_minimum_required(VERSION 4.5)

project(example LANGUAGES CXX)

if(!CMAKE_CXX_STDLIB_MODULES_JSON)
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
endif()

enable_testing()

add_library(example STATIC)
target_sources(
    example
    PUBLIC
        FILE_SET HEADERS FILES text_size.hpp
        FILE_SET CXX_MODULES FILES test_size.cppm
)
target_compile_features(example PUBLIC cxx_std_23)

add_executable(example_test main.cpp)
target_link_libraries(example_test PUBLIC example)

add_test(NAME example_test COMMAND example_test)
