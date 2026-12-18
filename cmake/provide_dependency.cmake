cmake_policy(VERSION 3.24)

include(FetchContent)

FetchContent_Declare(
    beman.transform_view
    GIT_REPOSITORY https://github.com/bemanproject/transform_view
    GIT_TAG main
    GIT_SHALLOW ON
    SYSTEM
    # TODO(CK): FIND_PACKAGE_ARGS 0.2.2 EXACT
)

FetchContent_Declare(
    beman.utf_view
    GIT_REPOSITORY https://github.com/bemanproject/utf_view
    GIT_TAG main
    GIT_SHALLOW ON
    SYSTEM
    # TODO(CK): FIND_PACKAGE_ARGS 0.3.0 EXACT
)

macro(_provide_dependency method depName)
    if("${depName}" STREQUAL "beman.transform_view")
        message(STATUS "${method}: depName=${depName}")
        FetchContent_MakeAvailable(${depName})
        set(${dep_name}_FOUND TRUE)
    elseif("${depName}" STREQUAL "beman.utf_view")
        message(STATUS "${method}: depName=${depName}")
        FetchContent_MakeAvailable(${depName})
        set(${dep_name}_FOUND TRUE)
    endif()
endmacro()

# Accepts find_package() only
cmake_language(
    SET_DEPENDENCY_PROVIDER _provide_dependency
    SUPPORTED_METHODS FIND_PACKAGE
)
