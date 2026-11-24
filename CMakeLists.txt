cmake_minimum_required(VERSION 3.16)
project(GradeBook LANGUAGES CXX)

# собираем программу на C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(gradebook
    src/main.cpp
    src/Console.cpp
    src/Journal.cpp
    src/Reports.cpp
    src/TextFileStorage.cpp
)
target_include_directories(gradebook PRIVATE include)

if(MSVC)
    # UTF-8 нужен для русского текста в программе
    target_compile_options(gradebook PRIVATE /utf-8 /W4)
else()
    target_compile_options(gradebook PRIVATE -Wall -Wextra -pedantic)
endif()
