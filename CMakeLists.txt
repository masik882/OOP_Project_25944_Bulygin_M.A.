cmake_minimum_required(VERSION 3.24)
project(GradeBook LANGUAGES CXX)

# собираем программу на C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build and register tests" OFF)
option(ENABLE_COVERAGE "Enable gcov coverage (GCC)" OFF)

if(ENABLE_COVERAGE AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(FATAL_ERROR "ENABLE_COVERAGE requires GCC")
endif()

function(configure_target target)
    if(MSVC)
        # UTF-8 нужен для русского текста в программе
        target_compile_options(${target} PRIVATE /utf-8 /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -pedantic)
    endif()
    if(ENABLE_COVERAGE)
        target_compile_options(${target} PRIVATE -O0 -g --coverage)
        target_link_options(${target} PRIVATE --coverage)
    endif()
endfunction()

add_library(gradebook_core STATIC
    src/Journal.cpp
    src/Reports.cpp
    src/TextFileStorage.cpp
)
target_include_directories(gradebook_core PUBLIC include)
configure_target(gradebook_core)

add_executable(gradebook src/main.cpp src/Console.cpp)
target_link_libraries(gradebook PRIVATE gradebook_core)
configure_target(gradebook)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT TARGET GTest::gtest_main)
        include(FetchContent)
        # используем тот же рантайм MSVC, что и у программы
        set(gtest_force_shared_crt ON)
        set(BUILD_GMOCK OFF)
        set(INSTALL_GTEST OFF)
        FetchContent_Declare(
            googletest
            URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
            URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
            TLS_VERIFY TRUE
            TIMEOUT 60
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    include(GoogleTest)

    add_executable(gradebook_tests tests/UnitTests.cpp tests/MenuTests.cpp src/Console.cpp)
    target_link_libraries(gradebook_tests PRIVATE gradebook_core GTest::gtest_main)
    configure_target(gradebook_tests)
    gtest_discover_tests(gradebook_tests PROPERTIES TIMEOUT 30)

    if(WIN32)
        add_executable(gradebook_console_tests tests/ConsoleTests.cpp)
        target_include_directories(gradebook_console_tests PRIVATE include)
        target_link_libraries(gradebook_console_tests PRIVATE GTest::gtest_main)
        configure_target(gradebook_console_tests)
        gtest_discover_tests(gradebook_console_tests PROPERTIES TIMEOUT 30)
    endif()
endif()
