cmake_minimum_required(VERSION 3.16)
project(day9 VERSION 1.0 LANGUAGES C CXX)

# Compiler settings
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

FetchContent_Declare(
    cadical_src
    GIT_REPOSITORY https://github.com/arminbiere/cadical.git
    GIT_TAG        rel-3.1.1
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(cadical_src)
# Collect library sources (excluding standalone CLI tools & C wrapper)
file(GLOB CADICAL_SOURCES CONFIGURE_DEPENDS "${cadical_src_SOURCE_DIR}/src/*.cpp" "${cadical_src_SOURCE_DIR}/src/*.c")
list(REMOVE_ITEM CADICAL_SOURCES
    "${cadical_src_SOURCE_DIR}/src/cadical.cpp"
    "${cadical_src_SOURCE_DIR}/src/mobical.cpp"
    "${cadical_src_SOURCE_DIR}/src/ipasir.cpp"
    "${cadical_src_SOURCE_DIR}/src/ccadical.cpp"
)
add_library(cadical STATIC ${CADICAL_SOURCES})
target_include_directories(cadical PUBLIC "${cadical_src_SOURCE_DIR}/src")
target_compile_definitions(cadical PRIVATE NBUILD NDEBUG VERSION="3.1.1")

# Add executable
add_executable(day9 day9.cpp)

# Include directory (optional)
target_include_directories(day9 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(day9 PRIVATE ctre::ctre cadical)

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(day9 PRIVATE -fdirectives-only
)
endif()

# Useful warnings
target_compile_options(day9 PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)
