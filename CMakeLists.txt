cmake_minimum_required(VERSION 3.28)

project(dopxx
    VERSION 0.1.0
    DESCRIPTION "Header-only data-oriented programming utilities"
    LANGUAGES CXX
)

include(GNUInstallDirs)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(DOPXX_TEST "build unit test program" ON)
option(DOPXX_INSTALL "enable dopxx installation" ON)

add_library(dopxx INTERFACE)
add_library(dopxx::dopxx ALIAS dopxx)

target_sources(dopxx
INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}
    FILES
        dopxx.hpp
)

target_include_directories(dopxx
INTERFACE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(dopxx INTERFACE cxx_std_20)

if(DOPXX_TEST)
    enable_testing()

    include(FetchContent)

    FetchContent_Declare(GTest
        URL "https://github.com/google/googletest/releases/download/v1.18.0/googletest-1.18.0.tar.gz"
        URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
        SYSTEM
        EXCLUDE_FROM_ALL
        FIND_PACKAGE_ARGS 1.18.0 EXACT
    )

    FetchContent_MakeAvailable(GTest)

    add_executable(dopxx_test 
        tests/dopxx_test.cpp
    )

    target_link_libraries(dopxx_test 
    PRIVATE
        dopxx::dopxx
        GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(dopxx_test)
endif()

if(DOPXX_INSTALL)
    list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
    
    include(Installation)
endif()