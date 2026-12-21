cmake_minimum_required(VERSION 3.16)
project(day7 VERSION 1.0 LANGUAGES CXX)

# Compiler settings
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(FAST_BUILD ON CACHE BOOL "" FORCE)
set(BUILD_CXX_EXE OFF CACHE BOOL "" FORCE)

get_directory_property(SAVED_COMPILE_OPTIONS COMPILE_OPTIONS)
set_directory_properties(PROPERTIES COMPILE_OPTIONS "")

FetchContent_Declare(
    highs
    GIT_REPOSITORY https://github.com/ERGO-Code/HiGHS.git
    GIT_TAG v1.16.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(highs)
set_directory_properties(PROPERTIES COMPILE_OPTIONS "${SAVED_COMPILE_OPTIONS}")

# Add executable
add_executable(day7 day7.cpp)

# Include directory (optional)
target_include_directories(day7 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(day7 PRIVATE ctre::ctre highs::highs)

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(day7 PRIVATE -fdirectives-only
)
endif()

# Useful warnings
target_compile_options(day7 PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)
