# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

cmake_minimum_required(VERSION 4.5)

project(example VERSION 0.1.0 LANGUAGES CXX)

if(!CMAKE_CXX_STDLIB_MODULES_JSON)
    message(
        FATAL_ERROR
        "CMAKE_CXX_STDLIB_MODULES_JSON is not supported by your toolchain!"
    )
endif()

if(PROJECT_IS_TOP_LEVEL)
    find_package(example 0.1.0 EXACT REQUIRED)
else()

    add_library(example STATIC)
    add_library(example::example ALIAS example)

    target_sources(
        example
        PUBLIC
            FILE_SET HEADERS BASE_DIRS .. FILES ../example/text_size.hpp
            FILE_SET CXX_MODULES BASE_DIRS .. FILES ../example/test_size.cppm
        # NOTE: not used to keep the implentaion as header only! CK
        # XXX PRIVATE ../example/text_size_impl.cpp
    )
    target_compile_features(example PUBLIC cxx_std_23)

    install(
        TARGETS example
        EXPORT example_Targets
        FILE_SET HEADERS
        FILE_SET CXX_MODULES DESTINATION modules
    )
    install(
        EXPORT example_Targets
        FILE exampleConfig.cmake
        NAMESPACE example::
        DESTINATION lib/cmake/example
        CXX_MODULES_DIRECTORY
        "."
    )

    include(CMakePackageConfigHelpers)
    write_basic_package_version_file(
        "exampleConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion # TODO(CK): NO! ARCH_INDEPENDENT
    )
    install(
        FILES "${PROJECT_BINARY_DIR}/exampleConfigVersion.cmake"
        DESTINATION lib/cmake/example
    )
endif()

enable_testing()

add_executable(example_test main.cpp)
target_link_libraries(example_test PUBLIC example::example)

add_test(NAME example_test COMMAND example_test)
