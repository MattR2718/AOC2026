cmake_minimum_required(VERSION 3.16)
project(day10 VERSION 1.0 LANGUAGES C CXX)

# Compiler settings
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add executable
add_executable(day10 day10.cpp)

# Include directory (optional)
target_include_directories(day10 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(day10 PRIVATE ctre::ctre)

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(day10 PRIVATE -fdirectives-only
)
endif()

# Useful warnings
target_compile_options(day10 PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)
