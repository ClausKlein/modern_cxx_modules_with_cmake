# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

cmake_minimum_required(VERSION 4.5)

set(BEMAN_UTF_VIEW_USE_MODULES YES)
set(BEMAN_TRANSFORM_VIEW_USE_MODULES YES)

project(utf_view_smoke LANGUAGES CXX)

enable_testing()
find_package(beman.utf_view CONFIG REQUIRED)

# XXX add_compile_definitions(BEMAN_UTF_VIEW_USE_MODULES=0 BEMAN_TRANSFORM_VIEW_USE_MODULES=0)

add_executable(utf_view_smoke main.cpp)
target_compile_features(utf_view_smoke PRIVATE cxx_std_23)

if(CMAKE_CXX_STDLIB_MODULES_JSON)
    set_target_properties(
        utf_view_smoke
        PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON
    )
endif()

target_link_libraries(
    utf_view_smoke
    PRIVATE beman::utf_view beman::transform_view
)
add_test(NAME utf_view_smoke COMMAND utf_view_smoke)

add_subdirectory(example)
