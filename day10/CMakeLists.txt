cmake_minimum_required(VERSION 3.16)
project(day10 VERSION 1.0 LANGUAGES C CXX CUDA)

# Compiler settings
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CUDA_STANDARD 20)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_ARCHITECTURES native)
set(CMAKE_CUDA_USE_RESPONSE_FILE_FOR_INCLUDES OFF)

# Add executable
add_executable(day10 day10.cpp)
# Include directory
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


# GPU executable
add_executable(day10_gpu day10_gpu.cpp bfs_gpu.cu)
target_include_directories(day10_gpu PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(day10_gpu PRIVATE ctre::ctre)

target_compile_options(day10_gpu PRIVATE
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:GNU>>:-fdirectives-only -Wall -Wextra -Wpedantic>
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:Clang>>:-Wall -Wextra -Wpedantic>
    $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:MSVC>>:/W4>
    $<$<COMPILE_LANGUAGE:CUDA>:--extended-lambda>
)
